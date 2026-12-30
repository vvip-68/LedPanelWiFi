import { enableProdMode } from '@angular/core';

import { environment } from './environments/environment';
import { AppComponent, customTooltipDefaults } from './app/app.component';
import { provideAnimations } from '@angular/platform-browser/animations';
import { bootstrapApplication } from '@angular/platform-browser';
import { withInterceptorsFromDi, provideHttpClient } from '@angular/common/http';
import { MAT_DIALOG_DATA } from '@angular/material/dialog';
import { MAT_TOOLTIP_DEFAULT_OPTIONS } from '@angular/material/tooltip';

if (environment.production) {
  enableProdMode();
}

// AI: модули (timepicker, datepicker, ngx-color, DragDrop, формы и прочие Material) в корень не подключаются:
// AI: каждый standalone-компонент импортирует нужное сам, а провайдеры датапикера живут в tab-texts.
// AI: Раньше всё перечислялось в importProvidersFrom - эти модули попадали в начальный бандл и грузились сразу.
bootstrapApplication(AppComponent, {
    providers: [
        { provide: MAT_TOOLTIP_DEFAULT_OPTIONS, useValue: customTooltipDefaults },
        { provide: MAT_DIALOG_DATA, useValue: [] },
        provideHttpClient(withInterceptorsFromDi()),
        provideAnimations()
    ]
})
  .then((ref) => {
    // Ensure Angular destroys itself on hot reloads.
    if ((window as { [key: string]: any })['ngRef']) {
      (window as { [key: string]: any })['ngRef'].destroy();
    }
    (window as { [key: string]: any })['ngRef']  = ref;
    // Otherwise, log the boot error
  })
  .catch(err => console.error(err));
