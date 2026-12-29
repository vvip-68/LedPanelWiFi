import {Component, OnDestroy, OnInit} from '@angular/core';
import {debounceTime, takeUntil} from 'rxjs';
import {CommonService} from '../../../services/common/common.service';
import {LanguagesService} from '../../../services/languages/languages.service';
import {ManagementService} from '../../../services/management/management.service';
import {WebsocketService} from '../../../services/websocket/websocket.service';
import {FormControl, FormsModule, ReactiveFormsModule, Validators} from "@angular/forms";
import {AppErrorStateMatcher, ipV4Validator, isNullOrUndefinedOrEmpty, lengthValidator, validateCharacters} from "../../../services/helper";
import {distinctUntilChanged} from "rxjs/operators";
import {InputRestrictionDirective} from '../../../directives/input-restrict.directive';
import {MatIconModule} from '@angular/material/icon';
import {MatButtonModule} from '@angular/material/button';
import {DisableControlDirective} from '../../../directives/disable-control.directive';
import {MatInputModule} from '@angular/material/input';
import {MatFormFieldModule} from '@angular/material/form-field';
import {Base} from "../../base.class";
import {MatCheckbox} from "@angular/material/checkbox";
import {MatSelectModule} from '@angular/material/select';

@Component({
  selector: 'app-tab-network-ssid',
  templateUrl: './tab-network-ssid.component.html',
  styleUrls: ['./tab-network-ssid.component.scss'],
  standalone: true,
  imports: [
    MatFormFieldModule,
    MatInputModule,
    FormsModule,
    ReactiveFormsModule,
    DisableControlDirective,
    MatButtonModule,
    MatIconModule,
    InputRestrictionDirective,
    MatCheckbox,
    MatSelectModule,
  ],
})
export class TabNetworkSsidComponent extends Base implements OnInit, OnDestroy {

  hidePassword = true;

  ssidFormControl = new FormControl('', [Validators.required]);
  passwordFormControl = new FormControl('', [Validators.required, lengthValidator(8, 64), validateCharacters(this.L.$('Недопустимые символы'))]);
  ipAddressFormControl = new FormControl('', [ipV4Validator()]);
  useDhcpFormControl = new FormControl(false);
  wifiBandFormControl = new FormControl(2);

  // Диапазон WiFi (2.4 / 5 ГГц) выбирается только для плат ESP32-C5 - у остальных WiFi только 2.4 ГГц
  isC5 = false;

  matcher = new AppErrorStateMatcher();

  constructor(
    public socketService: WebsocketService,
    public managementService: ManagementService,
    public commonService: CommonService,
    public L: LanguagesService
  ) {
    super();
  }

  ngOnInit() {

    this.socketService.isConnected$
      .pipe(takeUntil(this.destroy$), distinctUntilChanged(), debounceTime(1000))
      .subscribe((isConnected: boolean) => {
        if (isConnected) {
          const request = 'NW|NX|IP|IPC|DH|WB|MC';
          this.managementService.getKeys(request);
        }
      });

    this.managementService.stateKey$
      .pipe(takeUntil(this.destroy$))
      .subscribe((key: string) => {
        if (!isNullOrUndefinedOrEmpty(key)) {
          switch (key) {
            case 'NW':
              this.ssidFormControl.setValue(this.managementService.state.ssid);
              break;
            case 'NX':
              this.passwordFormControl.setValue(this.managementService.state.password);
              break;
            case 'IP':
              this.ipAddressFormControl.setValue(this.managementService.state.ip);
              break;
            case 'DH':
              this.useDhcpFormControl.setValue(this.managementService.state.useDHCP);
              break;
            case 'WB':
              this.wifiBandFormControl.setValue(this.managementService.state.wifi_band);
              break;
            case 'MC':
              // 'ESP32 C5', 'ESP32 C5 mini' - платы с поддержкой 5 ГГц
              this.isC5 = this.managementService.state.controller.startsWith('ESP32 C5');
              break;
          }
        }
      });
  }

  isDisabled(): boolean {
    return !this.socketService.isConnected;
  }

  isNetworkValid(): boolean {
    return this.ssidFormControl.valid && this.passwordFormControl.valid && this.ipAddressFormControl.valid;
  }

  applyNetwork($event: MouseEvent) {
    this.managementService.state.ssid = this.ssidFormControl.value as string;
    this.managementService.state.password = this.passwordFormControl.value as string;
    this.managementService.state.ip = this.ipAddressFormControl.value as string;
    this.managementService.state.useDHCP = this.useDhcpFormControl.value as boolean;
    this.managementService.state.wifi_band = this.wifiBandFormControl.value ?? 3;

    // $6 2|ssid_name - имя сети
    // $6 3|ssid_pwd  - пароль к сети
    this.socketService.sendText(`$6 2|${this.managementService.state.ssid}`);
    this.socketService.sendText(`$6 3|${this.managementService.state.password}`);

    // $21 1 IP1 IP2 IP3 IP4; - установить статический IP адрес подключения к локальной WiFi сети, пример: $21 1 192 168 0 106
    if (isNullOrUndefinedOrEmpty(this.managementService.state.ip)) {
      this.socketService.sendText('$21 1 0 0 0 0;');
    } else {
      const parts = this.managementService.state.ip.split('.');
      this.socketService.sendText(`$21 1 ${parts[0]} ${parts[1]} ${parts[2]} ${parts[3]};`);
    }

    // $21 3 X; - Использовать DHCP X=0|1
    this.socketService.sendText(`$21 3 ${this.managementService.state.useDHCP ? 1 : 0};`);

    // $21 4 X; - Диапазон WiFi (только ESP32-C5): 1 - 2.4 ГГц, 2 - 5 ГГц, 3 - авто (2.4 + 5 ГГц)
    if (this.isC5) {
      this.socketService.sendText(`$21 4 ${this.managementService.state.wifi_band};`);
    }

    // $21 2; Выполнить переподключение к сети WiFi
    this.socketService.sendText('$21 2;');
  }

}
