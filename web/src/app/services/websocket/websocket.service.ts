import {Injectable, OnDestroy} from '@angular/core';
import {BehaviorSubject, catchError, interval, Observable, Observer, Subject, throwError as observableThrowError, Subscription, takeUntil, takeWhile} from 'rxjs';
import {distinctUntilChanged, filter, map, share} from 'rxjs/operators';
import {WebSocketSubject, WebSocketSubjectConfig} from 'rxjs/webSocket';
import {environment} from "../../../environments/environment";
import {Base} from "../../components/base.class";
import {HttpClient, HttpHeaders} from "@angular/common/http";

export const WS = {
  // 'Топики' получения состояния из устройства
  ON: {
    // @formatter:off
    STATE:   'stt',   //- сообщения о текущем статусе параметров устройства - индивидуальный режим
    DATA:    'dta',	  // - отправка запрошенных данных клиенту, в ответ на полученную команду, например '$6 7
    ERROR:   'err',	  // - уведомления об ошибке клиенту
    ALARM:   'alm',	  // - сообщения о событиях будильника
    AMODE:   'amd',	  // - сообщения о наступлении событий авторежимов по времени
    WEATHER: 'wtr',	  // - сообщения о получении актуальной погоды
    TIME:    'tme',	  // - сообщения о синхронизации времени
    SDCARD:  'sdc',	  // - сообщения о событиях SD-карты (загрузка файла эффекта)
    TEXT:    'txt',	  // - сообщения о событиях бегущей строки - запуск, окончание
    E131:    'e131',  // - сообщения о событиях синхронизации между матрицами
    EDT:     'edt'	  // - сообщения c параметрами редактируемого эффекта
    // @formatter:on
  },
  // 'Топики' отправки команд в устройство
  SEND: {
    COMMAND: 'cmd',
    SCREEN:  'scr'   // AI: вкл/выкл поток состояния матрицы (страница "Экран")
  }
};

export interface IWebsocketService {
  on<T>(event: string): Observable<T>;

  send(event: string, data: any): void;

  sendText(text: string): void;

  status$: Observable<boolean>;
}

export interface IWsMessage<T> {
  e: string;
  d: T;
}

@Injectable({
  providedIn: 'root'
})
export class WebsocketService extends Base implements IWebsocketService, OnDestroy {

  // host - адрес, по которому Web-интерфейс обращается к контроллеру (WebSocket, файлы, загрузка).
  // production (собранный интерфейс на устройстве и web/tools/dev-server.mjs) - откуда открыта
  // страница, вместе с портом: window.location.host, а не hostname (иначе при отладке на порту,
  // отличном от 80, WebSocket уходил бы на ws://localhost/ws).
  // development (ng serve, http://localhost:4200) - адрес устройства из environment.devHost.
  public host: string = environment.production ? window.location.host : environment.devHost;

  private readonly config: WebSocketSubjectConfig<IWsMessage<any>>;

  // Observable для реконнекта по interval
  private reconnection$: Observable<number> | null = null;
  private websocket$: WebSocketSubject<IWsMessage<any>> | null = null;

  // сообщает, когда происходит коннект и реконнект
  private connection$: Observer<boolean> | null = null;

  // вспомогательный Observable для работы с подписками на сообщения
  private wsMessages$: Subject<IWsMessage<any>>;

  private url = `ws://${this.host}/ws`;

  private pingInterval = 30000;
  private reconnectInterval = 5000;
  private last_ping_time: number = Date.now();
  private sentPing = false;
  private gotPong = false;

  private webSocketSubscription!: Subscription;

  // -------------------------------------

  public firstConnect = true;
  public isConnected = false;
  public isConnected$ = new BehaviorSubject<boolean>(false);

  // статус соединения
  public status$: Observable<boolean>;

  // AI: поток кадров состояния матрицы (бинарные WebSocket-сообщения) для страницы "Экран":
  // AI: [ширина, высота, R,G,B ...] - см. wsScreenTick() в прошивке (web.ino)
  public screenFrames$ = new Subject<ArrayBuffer>();

  // -------------------------------------

  constructor(private httpClient: HttpClient) {
    super();

    this.config = {
      url: this.url,
      // AI: в одном WebSocket идут и текстовые JSON-сообщения состояния, и бинарные кадры экрана:
      // AI: deserializer разбирает JSON только для строк, бинарный кадр (ArrayBuffer) отдаётся как есть
      binaryType: 'arraybuffer',
      deserializer: (e: MessageEvent) => {
        if (typeof e.data === 'string') {
          try {
            return JSON.parse(e.data) as IWsMessage<any>;
          } catch {
            return null as unknown as IWsMessage<any>;
          }
        }
        return e.data as unknown as IWsMessage<any>;
      },
      closeObserver: {
        next: () => {
          // AI: отладочные console.log убраны - в prod-бандле они не вырезаются и засоряют консоль
          this.websocket$ = null;
          this.connection$?.next(false);
          this.reconnect();
        }
      },
      openObserver: {
        next: () => {
          this.connection$?.next(true);
          this.ping();
          this.firstConnect = false;
        }
      }
    };

    // статус соединения
    this.status$ = new Observable<boolean>((observer) => {
      this.connection$ = observer;
    }).pipe(share(), distinctUntilChanged());

    this.status$
      .pipe(takeUntil(this.destroy$))
      .subscribe((isConnected) => {
        if (this.isConnected !== isConnected) {
          this.isConnected = isConnected;
          this.isConnected$.next(this.isConnected);
        }
        if (isConnected) {
          document.body.classList.remove('noscroll');
        } else {
          document.body.classList.add('noscroll');
        }
      });

    // говорим, что что-то пошло не так + проверка полученных в сокет данных
    this.wsMessages$ = new Subject<IWsMessage<any>>();
    this.wsMessages$
      .pipe(takeUntil(this.destroy$))
      .subscribe({
        error: (error: ErrorEvent) => {
          console.error('WebSocket error!', error);
          this.connection$?.next(false);
        }
      });

    // Интервал проверки соединения - отвечает ли сервер (ping-pong)
    interval(this.pingInterval)
      .pipe(takeUntil(this.destroy$))
      .subscribe(() => {
        if (this.isConnected) {
          // AI: сравнение в миллисекундах (pingInterval - мс, не секунды): таймаут - два периода без ответа
          // AI: (раньше pingInterval / 1000 сравнивался с миллисекундами - условие было истинно всегда)
          if (this.sentPing && !this.gotPong && (Date.now() - this.last_ping_time) > this.pingInterval * 2) {
            // Сбросить флаги
            this.sentPing = false;
            this.last_ping_time = Date.now();
            this.connection$?.next(false);
            this.disconnect();
          }
        }
        this.ping();
      });

    this.connect();
  }

  private connect(): void {
    this.websocket$ = new WebSocketSubject(this.config); // создаем
    // если есть сообщения, шлем их в дальше,
    // если нет, ожидаем
    // реконнектимся, если получили ошибку
    this.webSocketSubscription = this.websocket$
      .pipe(takeUntil(this.destroy$))
      .subscribe({
        next: (message: IWsMessage<any>) => {
          // AI: любое входящее сообщение - признак живого соединения (как wsClientTouch() в прошивке);
          // AI: раньше pong() не вызывался нигде, gotPong оставался false и соединение рвалось по таймауту
          this.pong();
          // AI: бинарный кадр состояния матрицы - в отдельный поток (страница "Экран"), не в поток состояния
          if (message instanceof ArrayBuffer) {
            this.screenFrames$.next(message);
            return;
          }
          if (message != null) {
            this.wsMessages$.next(message);
          }
        },
        error: (error: Event) => {
          if (!this.websocket$) {
            // run reconnect if errors
            this.connection$?.next(false);
            this.reconnect();
          }
        }
      });
  }

  private disconnect(): void {
    // AI: сброс ping-флагов, чтобы следующее соединение начиналось с чистого состояния
    this.sentPing = false;
    this.gotPong = false;
    this.webSocketSubscription.unsubscribe();
  }

  private reconnect(): void {
    // Создаем interval со значением из reconnectInterval
    this.reconnection$ = interval(this.reconnectInterval)
      .pipe(takeWhile(() => !this.websocket$));

    // Пытаемся подключиться пока не подключимся
    this.reconnection$
      .pipe(takeUntil(this.destroy$))
      .subscribe({
        next: () => this.connect(),
        complete: () => {
          // Subject complete if reconnect attempts ending
          this.reconnection$ = null;
          if (!this.websocket$) {
            this.wsMessages$.complete();
            this.connection$?.complete();
          }
        },
        error: (error) => {
          console.error(error);
        }
      });
  }

  /*
  * send ping message to client
  * */
  private ping() {
    if (this.websocket$) {
      // AI: новый ping шлётся только если предыдущий получил ответ (или истёк таймаут в interval);
      // AI: иначе last_ping_time перезаписывался на каждом тике и таймаут не истекал никогда
      if (!this.sentPing) {
        this.websocket$?.next({e: 'cmd', d: '$6 7|FM|UP'});
        this.sentPing = true;
        this.gotPong = false;
        this.last_ping_time = Date.now();
      }
    } else if (this.reconnection$ == null) {
      this.reconnect();
    }
  }

  /*
  * answer on ping received
  * */
  public pong() {
    // AI: входящее сообщение получено - ответ на ping (раньше здесь же сбрасывался gotPong в false)
    this.sentPing = false;
    this.gotPong = true;
    if (!this.isConnected) {
      this.connection$?.next(true);
    }
  }

  /*
  * on message event
  * */
  public on = <T>(event: string): Observable<T> => {
    return this.wsMessages$.pipe(
      filter((message: IWsMessage<any>) => message.e === event),
      map((message: IWsMessage<any>) => message.d)
    );
  };

  /*
  * on message to server
  * */
  public send(event: string, data: any = {}): void {
    if (this.isConnected) {
      // AI: команды устройству ("cmd") и управление потоком состояния матрицы ("scr", страница "Экран")
      if (event === WS.SEND.COMMAND || event === WS.SEND.SCREEN) {
        this.websocket$?.next({e: event, d: data});
      }
    }
  }

  /*
  * on send text command message to server
  * */
  public sendText(text: string): void {
    this.send(WS.SEND.COMMAND, text);
  }

  // AI: включить/выключить поток состояния матрицы (страница "Экран" активна / неактивна)
  public sendScreenStream(on: boolean): void {
    this.send(WS.SEND.SCREEN, on ? '1' : '0');
  }

  public getFile(fileName: string): Observable<any> {

    // https://github.com/angular/angular/issues/18586
    const reForFilenameExtension = /(?:\.([^.]+))?$/;
    const ext = reForFilenameExtension.exec(fileName)?.[1] ?? '';

    // Содержимое запрашивается как text/plain - безопасный тип; для tar/tgz - form-urlencoded
    // https://stackoverflow.com/questions/25727306/request-header-field-access-control-allow-headers-is-not-allowed-by-access-contr
    let headers = new HttpHeaders().set('content-type',
      ext === 'tar' || ext === 'tgz' ? 'application/x-www-form-urlencoded; charset=UTF-8' : 'text/plain');
    // Заголовки Cache-Control/Pragma не входят в список CORS-безопасных: при отладке через ng serve
    // (страница http://localhost:4200, устройство - другой адрес) браузер из-за них делает
    // предварительный запрос OPTIONS к файлу на устройстве, а прошивка OPTIONS обрабатывает только
    // для "/". Поэтому в development-режиме отправляется только content-type (text/plain - безопасный).
    if (environment.production) {
      headers = headers.set('Cache-Control', 'no-cache, no-store, must-revalidate, post-check=0, pre-check=0').set('Pragma', 'no-cache');
    }
    const url = `http://${this.host}/${fileName}`;

    // AI: 4 почти одинаковые ветки сведены в одну: различался только responseType
    // AI: (txt - text, tar/tgz - blob, json и прочие/без расширения - json); отладочный tap(logResponse) убран
    const request$: Observable<any> = ext === 'txt'
      ? this.httpClient.get(url, { headers: headers, responseType: 'text' })
      : (ext === 'tar' || ext === 'tgz')
        ? this.httpClient.get(url, { headers: headers, responseType: 'blob' })
        : this.httpClient.get(url, { headers: headers, responseType: 'json' });
    return request$.pipe(catchError(error => {
      return observableThrowError(error);
    }));
  }

  public handleError(caller: Object | string, msg: string, response?: any) {
    const name = typeof caller === 'string' ? caller : caller.constructor.name;
    // AI: handleWarning/handleInfo/handleTrace не использовались - удалены
    window.console.group(name);
    window.console.error(msg, response);
    window.console.groupEnd();
  }

  override ngOnDestroy() {
    this.webSocketSubscription.unsubscribe();
    super.ngOnDestroy();
  }
}
