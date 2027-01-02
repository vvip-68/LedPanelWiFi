import {
  AfterViewInit,
  Component,
  ElementRef,
  Inject,
  Input,
  OnChanges,
  OnDestroy,
  OnInit,
  SimpleChanges,
  ViewChild
} from '@angular/core';
import {DOCUMENT} from '@angular/common';
import {debounceTime, fromEvent, takeUntil} from 'rxjs';
import {distinctUntilChanged} from 'rxjs/operators';
import {CommonService} from '../../../services/common/common.service';
import {LanguagesService} from '../../../services/languages/languages.service';
import {ManagementService} from '../../../services/management/management.service';
import {WebsocketService} from '../../../services/websocket/websocket.service';
import {Base} from '../../base.class';

// AI: страница "Экран" - виртуальное поле матрицы, на котором отображается живое состояние светодиодов.
// AI: кадры приходят с устройства по WebSocket (бинарные сообщения: [ширина, высота, R,G,B ...]) только пока
// AI: страница активна; при уходе со страницы поток останавливается (см. wsScreenTick() в web.ino)
@Component({
  selector: 'app-tab-screen',
  templateUrl: './tab-screen.component.html',
  styleUrls: ['./tab-screen.component.scss'],
  standalone: true,
  imports: [],
})
export class TabScreenComponent extends Base implements OnInit, OnDestroy, AfterViewInit, OnChanges {

  // AI: активна ли страница "Экран" (AppComponent передаёт по индексу выбранной вкладки)
  @Input() active: boolean = false;

  @ViewChild('canvas') canvas!: ElementRef<HTMLCanvasElement>;

  private cellSize: number = 0;
  private cols: number = 0;              // ширина поля в светодиодах
  private rows: number = 0;              // высота поля в светодиодах
  private matrixWidth: number = 0;       // ширина поля в px
  private matrixHeight: number = 0;      // высота поля в px

  private frameWidth: number = 0;        // размеры пришедшего с устройства кадра
  private frameHeight: number = 0;
  private off: HTMLCanvasElement | null = null;       // AI: offscreen-канвас 1 px = 1 светодиод
  private offCtx: CanvasRenderingContext2D | null = null;
  private imageData: ImageData | null = null;

  private streamRequested: boolean = false;

  private isMobile: boolean = false;

  constructor(@Inject(DOCUMENT) private document: Document,
              public socketService: WebsocketService,
              public managementService: ManagementService,
              public commonService: CommonService,
              public L: LanguagesService) {
    super();
  }


  ngOnInit() {
    const ua = navigator.userAgent;
    this.isMobile = /(tablet|ipad|playbook|silk)|(android(?!.*mobi))/i.test(ua)
      || /Mobile|iP(hone|od)|Android|BlackBerry|IEMobile|Kindle|Silk-Accelerated|(hpw|web)OS|Opera M(obi|ini)/.test(ua);

    fromEvent(window, 'resize')
      .pipe(takeUntil(this.destroy$), debounceTime(250))
      .subscribe(() => { this.drawCanvas(); });

    // AI: кадры состояния матрицы с устройства
    this.socketService.screenFrames$
      .pipe(takeUntil(this.destroy$))
      .subscribe((buffer: ArrayBuffer) => { this.onFrame(buffer); });

    // AI: переключение вкладки браузера / сворачивание окна - поток останавливается, при возврате возобновляется
    fromEvent(this.document, 'visibilitychange')
      .pipe(takeUntil(this.destroy$))
      .subscribe(() => { this.updateStream(); });

    // AI: разрыв/восстановление соединения с устройством
    this.socketService.isConnected$
      .pipe(takeUntil(this.destroy$), distinctUntilChanged())
      .subscribe(() => { this.updateStream(); });

    // AI: размеры матрицы (W|H) нужны для поля, пока не пришёл первый кадр
    this.managementService.stateKey$
      .pipe(takeUntil(this.destroy$))
      .subscribe((key: string) => {
        if (key === 'W' || key === 'H') {
          this.drawCanvas();
        }
      });

    if (this.socketService.isConnected) {
      this.managementService.getKeys('W|H');
    }
  }

  ngOnChanges(changes: SimpleChanges) {
    if (changes['active']) {
      this.updateStream();
    }
  }

  ngAfterViewInit() {
    this.drawCanvas();
    this.updateStream();
  }

  override ngOnDestroy() {
    // AI: страница закрывается - остановить поток до отписки от соединения
    if (this.streamRequested) {
      this.streamRequested = false;
      this.socketService.sendScreenStream(false);
    }
    super.ngOnDestroy();
  }

  // AI: запросить поток, только если страница активна, вкладка браузера видима и есть соединение
  private updateStream() {
    const want = this.active && this.socketService.isConnected && !this.document.hidden;
    if (want === this.streamRequested) return;
    this.streamRequested = want;
    this.socketService.sendScreenStream(want);
  }


  // AI: разобрать бинарный кадр [ширина, высота, R,G,B ...] и вывести его на поле
  private onFrame(buffer: ArrayBuffer) {
    const data = new Uint8Array(buffer);
    if (data.length < 2) return;
    const w = data[0];
    const h = data[1];
    if (w < 1 || h < 1 || data.length < 2 + w * h * 3) return;

    if (w !== this.frameWidth || h !== this.frameHeight || this.off === null) {
      this.frameWidth = w;
      this.frameHeight = h;
      this.createOffscreen();
      this.drawCanvas();       // AI: размер поля зависит от размеров матрицы - пересчитать
    }

    if (this.imageData === null || this.offCtx === null) return;

    const px = this.imageData.data;
    let p = 2;
    for (let i = 0, n = w * h; i < n; i++) {
      px[i * 4] = data[p++];
      px[i * 4 + 1] = data[p++];
      px[i * 4 + 2] = data[p++];
      px[i * 4 + 3] = 255;
    }
    this.offCtx.putImageData(this.imageData, 0, 0);
    this.compose();
  }

  private createOffscreen() {
    this.off = this.document.createElement('canvas');
    this.off.width = this.frameWidth;
    this.off.height = this.frameHeight;
    this.offCtx = this.off.getContext('2d');
    this.imageData = this.offCtx !== null
      ? this.offCtx.createImageData(this.frameWidth, this.frameHeight)
      : null;
  }


  // AI: пересчитать размер поля (как в tab-draw: по ширине/высоте окна, ячейка не больше 35 px, целая)
  private drawCanvas() {
    if (!this.canvas) return;

    const width = Math.min(960, this.document.body.clientWidth - (this.isMobile ? 24 : 40));
    const height = this.document.body.clientHeight - 175;

    let w = this.frameWidth;
    let h = this.frameHeight;
    if (w < 1 || h < 1) {
      // AI: кадров еще не было - размеры берем из состояния устройства (W|H)
      w = this.managementService.state.width;
      h = this.managementService.state.height;
    }

    const canvas = this.canvas.nativeElement;
    const ctx = canvas.getContext('2d');
    if (ctx === null) return;

    if (w < 1 || h < 1) {
      // AI: размеры матрицы еще неизвестны - поле пустое
      canvas.width = 0;
      canvas.height = 0;
      this.cols = 0;
      this.rows = 0;
      this.cellSize = 0;
      return;
    }

    let cellSize = Math.floor(Math.min(width / w, height / h));
    if (cellSize < 1) cellSize = 1;
    if (cellSize > 35) cellSize = 35;

    this.cellSize = cellSize;
    this.cols = w;
    this.rows = h;
    this.matrixWidth = w * cellSize;
    this.matrixHeight = h * cellSize;

    canvas.width = this.matrixWidth;
    canvas.height = this.matrixHeight;

    this.compose();
  }

  // AI: вывести последний принятый кадр (масштаб без сглаживания) и нарисовать сетку по ячейкам
  private compose() {
    if (!this.canvas) return;

    const canvas = this.canvas.nativeElement;
    const ctx = canvas.getContext('2d');
    if (ctx === null || this.cellSize < 1) return;

    const mw = this.matrixWidth;
    const mh = this.matrixHeight;

    if (this.off !== null && this.frameWidth > 0 && this.frameHeight > 0) {
      ctx.imageSmoothingEnabled = false;
      ctx.drawImage(this.off, 0, 0, this.frameWidth, this.frameHeight, 0, 0, mw, mh);
    } else {
      ctx.fillStyle = '#000000';
      ctx.fillRect(0, 0, mw, mh);
    }

    // Сетка по границам светодиодов (цвет линий - как в tab-draw)
    ctx.strokeStyle = '#888888';
    ctx.lineWidth = 1;
    ctx.beginPath();
    for (let i = 1; i < this.cols; i++) {
      const x = i * this.cellSize + 0.5;
      ctx.moveTo(x, 0);
      ctx.lineTo(x, mh);
    }
    for (let i = 1; i < this.rows; i++) {
      const y = i * this.cellSize + 0.5;
      ctx.moveTo(0, y);
      ctx.lineTo(mw, y);
    }
    ctx.stroke();

    // Внешняя рамка
    ctx.beginPath();
    ctx.rect(0.5, 0.5, mw - 1, mh - 1);
    ctx.stroke();
  }
}
