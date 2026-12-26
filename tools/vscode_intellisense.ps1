# vscode_intellisense.ps1
# Две первые строки - обычные комментарии. Они нужны, потому что из-за ведущего символа BOM
# расширение PowerShell не распознает блочный комментарий в самом начале файла.
<#
  vscode_intellisense.ps1
  ------------------------------------------------------------------------
  Генерирует .vscode\c_cpp_properties.json (конфигурация "Arduino") для IntelliSense
  VS Code по compilation database, которую создает arduino-cli
  (compile --only-compilation-database, без реальной компиляции).

  Arduino IDE 2.x / расширение Arduino Maker Workshop делают то же самое после
  успешной сборки. Скрипт нужен, чтобы получить рабочий IntelliSense сразу,
  до первой сборки из VS Code, и чтобы переключать конфигурацию ESP32/ESP8266.

  Аргументы компиляции из compilation database разворачиваются полностью,
  включая response-файлы (@файл) и опции -iprefix / -iwithprefixbefore -
  начиная с ядра esp32 3.x/4.x arduino-cli передает через них почти все -I и -D.

  Дополнительно скрипт собирает .build\intellisense\sketch_prototypes.h - заголовок
  с прототипами всех функций скетча (берутся из склеенного arduino-cli файла
  sketch\<ИмяСкетча>.ino.cpp) и подключает его через forcedInclude. Arduino IDE
  добавляет такие прототипы в .ino автоматически, VS Code (cpptools) - нет, поэтому
  без них IntelliSense не видит функции соседних .ino. Чтобы такой заголовок можно
  было подключать к любому .ino, все локальные .h скетча должны иметь #pragma once -
  скрипт проверяет это и предупреждает о пропущенных.

  В тот же заголовок скрипт переносит из .ino то, что arduino-cli при склейке видит
  во всех файлах, а cpptools - нет:
    * #define из .ino, чье имя используется в .ino, склеиваемом позже, а также
      макросы, на которые опираются перенесенные в заголовок объявления;
    * extern-объявления глобальных переменных, определенных в .ino;
    * прототипы с аргументами по умолчанию (default-аргумент есть только в .ino);
    * прототипы функций, которых нет в блоке arduino-cli (например, с параметром -
      указателем на функцию).

  Еще скрипт добавляет в includePath include-папки тех библиотек ядра платформы
  (папка libraries ядра), чьи заголовки упомянуты в #include файлов скетча.
  arduino-cli передает -I только для библиотек, подключенных в активной ветви #if,
  а cpptools сообщает "cannot open source file" даже для заголовков из неактивных
  ветвей (ArduinoOTA.h при USE_OTA == 0, SD.h/SPI.h при USE_SD == 0 и т.п.).

  Ограничение (такое же, как в Arduino IDE): типы (typedef/struct/enum) и
  объявления, которые их используют, по-прежнему видны только в своем .ino, так
  как каждый .ino для IntelliSense - отдельная единица трансляции. Дублировать
  typedef в заголовке нельзя: в файле-владельце это дало бы redefinition, поэтому
  такие объявления скрипт пропускает.

  Примеры:
    .\tools\vscode_intellisense.ps1                         # ESP32 (esp32:esp32:esp32)
    .\tools\vscode_intellisense.ps1 -Platform esp8266        # NodeMCU 1.0 (esp8266:esp8266:nodemcuv2)
    .\tools\vscode_intellisense.ps1 -Fqbn esp32:esp32:lolin32
    .\tools\vscode_intellisense.ps1 -UseExistingDatabase     # только пересобрать json по готовой базе
    .\tools\vscode_intellisense.ps1 -NoPrototypes            # без прототипов функций скетча

  ВНИМАНИЕ: папка .build содержит копию папки скетча (в том числе a_def_pass.h),
  она добавлена в .gitignore и не должна попадать в репозиторий.
#>
param(
  [ValidateSet('esp32', 'esp8266')]
  [string]$Platform,

  [string]$Fqbn,

  [string]$ArduinoCli,

  [switch]$UseExistingDatabase,

  [switch]$NoPrototypes
)

# Значения по умолчанию заданы в коде, а не в param(): со строковыми значениями по
# умолчанию в param() расширение PowerShell дает ложные ошибки разбора.
if ([string]::IsNullOrEmpty($Platform)) { $Platform = 'esp32' }
if ($null -eq $Fqbn) { $Fqbn = '' }
if ($null -eq $ArduinoCli) { $ArduinoCli = '' }

$ErrorActionPreference = 'Stop'

$repoRoot       = Split-Path -Parent $PSScriptRoot
$sketchDir      = Join-Path $repoRoot 'firmware\LedPanelWiFi_v1.14'
$vscodeDir      = Join-Path $sketchDir '.vscode'
$cppPropsPath   = Join-Path $vscodeDir 'c_cpp_properties.json'
$buildDir       = Join-Path $repoRoot (Join-Path '.build' $Platform)
$dbPath         = Join-Path $buildDir 'compile_commands.json'
$buildOptions   = Join-Path $buildDir 'build.options.json'
$intellisenseDir = Join-Path $repoRoot '.build\intellisense'
$protoHeaderPath = Join-Path $intellisenseDir 'sketch_prototypes.h'

$defaultFqbns = @{ esp32 = 'esp32:esp32:esp32'; esp8266 = 'esp8266:esp8266:nodemcuv2' }
if (-not $Fqbn) { $Fqbn = $defaultFqbns[$Platform] }

function Find-ArduinoCli {
  param([string]$Explicit)

  if ($Explicit) {
    if (Test-Path -LiteralPath $Explicit) { return (Resolve-Path -LiteralPath $Explicit).Path }
    throw "Указанный arduino-cli не найден: $Explicit"
  }

  # 1) встроенный в расширение VS Code Arduino Maker Workshop
  $extRoot = Join-Path $env:USERPROFILE '.vscode\extensions'
  if (Test-Path -LiteralPath $extRoot) {
    $ext = Get-ChildItem -LiteralPath $extRoot -Directory -Filter 'thelastoutpostworkshop.arduino-maker-workshop*' -ErrorAction SilentlyContinue |
           Sort-Object Name -Descending | Select-Object -First 1
    if ($ext) {
      $candidate = Join-Path $ext.FullName 'arduino_cli\win32\arduino-cli.exe'
      if (Test-Path -LiteralPath $candidate) { return $candidate }
    }
  }

  # 2) встроенный в Arduino IDE 2.x
  $ideCandidates = @(
    'C:\Program Files\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe',
    (Join-Path $env:LOCALAPPDATA 'Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe')
  )
  foreach ($c in $ideCandidates) { if (Test-Path -LiteralPath $c) { return $c } }

  # 3) из PATH
  $cmd = Get-Command arduino-cli -ErrorAction SilentlyContinue
  if ($cmd) { return $cmd.Source }

  throw 'arduino-cli не найден. Укажите путь параметром -ArduinoCli или установите Arduino IDE 2.x / расширение Arduino Maker Workshop.'
}

if (-not $UseExistingDatabase -or -not (Test-Path -LiteralPath $dbPath)) {
  $cli = Find-ArduinoCli -Explicit $ArduinoCli
  Write-Host "arduino-cli : $cli"
  Write-Host "board (fqbn): $Fqbn"
  Write-Host "build-path  : $buildDir"

  if (-not (Test-Path -LiteralPath $buildDir)) { New-Item -ItemType Directory -Force -Path $buildDir | Out-Null }

  & $cli compile --fqbn $Fqbn --only-compilation-database --build-path $buildDir $sketchDir | Out-Host
  if ($LASTEXITCODE -ne 0) { throw "arduino-cli compile завершился с ошибкой (код $LASTEXITCODE)" }
}

if (-not (Test-Path -LiteralPath $dbPath)) { throw "Не найден $dbPath" }
$db = Get-Content -LiteralPath $dbPath -Raw -Encoding UTF8 | ConvertFrom-Json

# Запись для скетча - склеенный arduino-cli файл sketch\<ИмяСкетча>.ino.cpp
$entry = $db | Where-Object { $_.file -like '*\sketch\*.ino.cpp' } | Select-Object -First 1
if (-not $entry) { throw 'В compile_commands.json не найдена запись для sketch\*.ino.cpp' }

$argsList = @($entry.arguments)
if ($argsList.Count -eq 0) { throw 'В записи compile_commands.json нет аргументов компиляции' }

# ---------------------------------------------------------------------------
# Разворачивание response-файлов (@файл)
#
# Начиная с ядра esp32 3.x/4.x arduino-cli передает компилятору большую часть
# опций через response-файлы: @...\esp32-libs\<ver>\flags\cpp_flags, ...\defines,
# ...\includes, а также @...\build_opt.h, @...\file_opts (опции внутри файлов
# разделены пробелами). cpptools такие аргументы сам не разворачивает, поэтому
# читаем их здесь и раскладываем на includePath / defines / compilerArgs.
# ---------------------------------------------------------------------------
function Add-ExpandedArgs {
  param(
    [string[]]$Arguments,
    [int]$Depth = 0
  )

  $result = New-Object 'System.Collections.Generic.List[string]'
  foreach ($a in $Arguments) {
    if ($a -cmatch '^@(.+)$' -and $Depth -lt 8) {
      $rsp = $Matches[1]
      if (Test-Path -LiteralPath $rsp) {
        # Пробелы внутри значений не встречаются (кавычки в -D экранированы: \"),
        # поэтому достаточно разбить по пробельным символам
        $text  = Get-Content -LiteralPath $rsp -Raw -Encoding UTF8
        $inner = @($text -split '\s+' | Where-Object { $_ })
        foreach ($x in (Add-ExpandedArgs -Arguments $inner -Depth ($Depth + 1))) { $result.Add($x) }
        continue
      }
      Write-Warning "Не найден response-файл из compile_commands.json: $rsp"
    }
    $result.Add($a)
  }
  # Без унарной запятой: массив разворачивается в pipeline, вызывающая сторона
  # собирает результат через @(...)
  return $result.ToArray()
}

# cpptools не знает сокращенных имен стандартов (2a/2b/2c) - приводим к значениям из enum cppStandard
function ConvertTo-StdName {
  param([string]$Std)

  if ($Std -cmatch '^(gnu\+\+|c\+\+)(98|03|11|14|17|20|23|26)$') { return $Std }
  if ($Std -cmatch '^(gnu\+\+|c\+\+)1z$') { return ($Matches[1] + '17') }
  if ($Std -cmatch '^(gnu\+\+|c\+\+)2a$') { return ($Matches[1] + '20') }
  if ($Std -cmatch '^(gnu\+\+|c\+\+)2b$') { return ($Matches[1] + '23') }
  if ($Std -cmatch '^(gnu\+\+|c\+\+)2c$') { return ($Matches[1] + '26') }
  return $null
}

$flatArgs = @(Add-ExpandedArgs -Arguments $argsList)

$compiler    = $flatArgs[0]
# В compilation database компилятор записан без расширения (.exe) - добавляем, если файл существует
if (-not (Test-Path -LiteralPath $compiler) -and (Test-Path -LiteralPath ($compiler + '.exe'))) {
  $compiler = $compiler + '.exe'
}
$includeSet   = New-Object 'System.Collections.Generic.HashSet[string]'
$defineSet    = New-Object 'System.Collections.Generic.HashSet[string]'
$compilerArgs = New-Object 'System.Collections.Generic.List[string]'
$cppStandard  = 'c++17'
$cStandard    = 'gnu11'
$iprefix      = ''

# Внимание: сравнения регистрозависимые (-ceq / -cmatch), иначе -iprefix и
# -iwithprefixbefore принимаются за -I<путь>
for ($i = 1; $i -lt $flatArgs.Count; $i++) {
  $a = $flatArgs[$i]

  # -iprefix <dir> - префикс для последующих -iwithprefixbefore / -iwithprefix
  if ($a -ceq '-iprefix' -and ($i + 1) -lt $flatArgs.Count) {
    $iprefix = $flatArgs[$i + 1].Trim('"').Replace('/', '\').TrimEnd('\')
    $i++
    continue
  }

  # -iwithprefixbefore <dir> - путь относительно префикса из -iprefix
  if ($a -cmatch '^-i(withprefixbefore|withprefix|afterprefix)$' -and ($i + 1) -lt $flatArgs.Count) {
    $rel = $flatArgs[$i + 1].Trim('"').Replace('/', '\')
    $i++
    $inc = if ($iprefix) { Join-Path $iprefix $rel } else { $rel }
    # Часть путей в установленном ядре может отсутствовать - такие пропускаем
    if ((Test-Path -LiteralPath $inc) -and -not $includeSet.Contains($inc)) { [void]$includeSet.Add($inc) }
    # В compilerArgs путь не переносим - он уже развернут в includePath
    continue
  }

  # -I<dir> / -I <dir>
  if ($a -ceq '-I' -and ($i + 1) -lt $flatArgs.Count) {
    $inc = $flatArgs[$i + 1].Trim('"').Replace('/', '\')
    $i++
    if ($inc.Length -gt 0) { [void]$includeSet.Add($inc) }
    $compilerArgs.Add('-I' + $inc)
    continue
  }
  if ($a -cmatch '^-I(.+)$') {
    $inc = $Matches[1].Trim('"').Replace('/', '\')
    if ($inc.Length -gt 0) { [void]$includeSet.Add($inc) }
    $compilerArgs.Add($a)
    continue
  }

  # -D<name> / -D <name>
  if ($a -ceq '-D' -and ($i + 1) -lt $flatArgs.Count) {
    $def = $flatArgs[$i + 1]
    $i++
    if ($def.Length -gt 0) { [void]$defineSet.Add($def) }
    $compilerArgs.Add('-D' + $def)
    continue
  }
  if ($a -cmatch '^-D(.+)$') {
    # Кавычки внутри значения -D - часть define (например MBEDTLS_CONFIG_FILE="mbedtls/esp_config.h"), их не трогаем
    $def = $Matches[1]
    if ($def.Length -gt 0) { [void]$defineSet.Add($def) }
    $compilerArgs.Add($a)
    continue
  }

  # -std=...
  if ($a -cmatch '^-std=(.+)$') {
    $std = ConvertTo-StdName -Std $Matches[1]
    if ($std) {
      if ($std -like '*++*') { $cppStandard = $std } else { $cStandard = $std }
    }
    $compilerArgs.Add($a)
    continue
  }

  $compilerArgs.Add($a)
}

# Скетч и пользовательские библиотеки (как делает расширение Arduino Maker Workshop)
$sketchGlob = ($sketchDir.Replace('\', '/')) + '/**'
[void]$includeSet.Add($sketchGlob)
if (Test-Path -LiteralPath $buildOptions) {
  try {
    $bo = Get-Content -LiteralPath $buildOptions -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($bo.otherLibrariesFolders) {
      foreach ($libFolder in ($bo.otherLibrariesFolders -split ',')) {
        $libFolder = $libFolder.Trim()
        if ($libFolder) { [void]$includeSet.Add((($libFolder.Replace('\', '/')) + '/**')) }
      }
    }
  } catch { Write-Warning "Не удалось прочитать build.options.json: $_" }
}

# ---------------------------------------------------------------------------
# Библиотеки ядра платформы (папка libraries ядра)
#
# arduino-cli передает -I только для библиотек, подключенных в активной ветви #if.
# Заголовки из неактивных ветвей (ArduinoOTA.h при USE_OTA == 0, SD.h и SPI.h при
# USE_SD == 0, SoftwareSerial.h при ESP8266 + USE_MP3 == 1, ...) в includePath не
# попадают, и cpptools пишет "cannot open source file" - при смене настроек в
# a_def_devc.h или при открытии заголовка отдельно. Поэтому добавляем include-папки
# библиотек ядра, чьи заголовки встречаются в #include файлов скетча.
# ---------------------------------------------------------------------------
$coreLibrariesDir = ''
foreach ($inc in $includeSet) {
  if ($inc -match '^(.+)\\cores\\[^\\]+$') {
    $candidate = Join-Path $Matches[1] 'libraries'
    if (Test-Path -LiteralPath $candidate) { $coreLibrariesDir = $candidate; break }
  }
}

$coreLibIncludes = 0
if ($coreLibrariesDir) {
  $wantedHeaders = New-Object 'System.Collections.Generic.HashSet[string]'
  $sketchSources = Get-ChildItem -LiteralPath $sketchDir -File -ErrorAction SilentlyContinue |
                   Where-Object { @('.ino', '.h', '.hpp', '.c', '.cpp') -contains $_.Extension.ToLower() }
  foreach ($src in $sketchSources) {
    $srcText = Get-Content -LiteralPath $src.FullName -Raw -Encoding UTF8
    foreach ($m in [regex]::Matches($srcText, '(?m)^\s*#\s*include\s*[<"]([^>"]+)[>"]')) {
      [void]$wantedHeaders.Add($m.Groups[1].Value)
    }
  }

  foreach ($lib in (Get-ChildItem -LiteralPath $coreLibrariesDir -Directory -ErrorAction SilentlyContinue)) {
    # В ядре ESP32 заголовки лежат в подпапке src, в ядре ESP8266 - прямо в папке библиотеки
    $libInclude = Join-Path $lib.FullName 'src'
    if (-not (Test-Path -LiteralPath $libInclude)) { $libInclude = $lib.FullName }
    if ($includeSet.Contains($libInclude)) { continue }
    foreach ($h in $wantedHeaders) {
      if (Test-Path -LiteralPath (Join-Path $libInclude $h)) {
        [void]$includeSet.Add($libInclude)
        $coreLibIncludes++
        break
      }
    }
  }
}

# Arduino.h - принудительно подключаемый заголовок (как в Arduino IDE)
$forcedInclude = @()
foreach ($inc in $includeSet) {
  $plain = $inc.Replace('**', '').TrimEnd('\', '/')
  $arduinoH = Join-Path $plain 'Arduino.h'
  if (Test-Path -LiteralPath $arduinoH) { $forcedInclude = @($arduinoH); break }
}

# ---------------------------------------------------------------------------
# Разбор объявлений, сделанных прямо в .ino
#
# arduino-cli склеивает все .ino в один файл, поэтому глобальные переменные,
# макросы, типы и default-аргументы видны во всех .ino. В блок прототипов
# (sketch_prototypes.h) arduino-cli их не переносит, а cpptools компилирует
# каждый .ino отдельно и пишет "identifier ... is undefined". Поэтому в
# заголовок дополнительно попадают:
#   * extern-объявления глобальных переменных, определенных в .ino;
#   * #define из .ino, чье имя встречается в другом файле скетча (и файл-владелец
#     идет в порядке склейки раньше, иначе макрос в сборке не виден), а также
#     макросы, которые встречаются в перенесенных в заголовок объявлениях
#     (extern, прототипы) - они могут быть определены в том же .ino;
#   * прототипы с аргументами по умолчанию (default есть только в .ino);
#   * прототипы функций, которых нет в блоке arduino-cli (например, с
#     параметром - указателем на функцию: loadDescriptor(const animation_t (*))).
# Типы (typedef/struct/enum), объявленные прямо в .ino, НЕ дублируются: в самом
# файле-владельце это дало бы redefinition. Объявления с такими типами и
# прототипы с ними в сигнатуре пропускаются (см. ограничение в шапке).
# ---------------------------------------------------------------------------

# Убирает комментарии и содержимое строковых/символьных литералов, чтобы
# скобки и точки с запятой внутри них не сбивали разбор
function Remove-CodeNoise {
  param([string]$Text)

  $sb = New-Object System.Text.StringBuilder
  $i = 0
  $n = $Text.Length
  $inBlock = $false

  while ($i -lt $n) {
    $c = $Text[$i]
    if ($inBlock) {
      if ($c -eq '*' -and ($i + 1) -lt $n -and $Text[$i + 1] -eq '/') { $inBlock = $false; $i += 2; continue }
      if ($c -eq "`r") { $i++; continue }
      if ($c -eq "`n") { [void]$sb.Append("`n") }
      $i++
      continue
    }
    if ($c -eq '/' -and ($i + 1) -lt $n -and $Text[$i + 1] -eq '/') {
      while ($i -lt $n -and $Text[$i] -ne "`n") { $i++ }
      continue
    }
    if ($c -eq '/' -and ($i + 1) -lt $n -and $Text[$i + 1] -eq '*') { $inBlock = $true; $i += 2; continue }
    if ($c -eq '"' -or $c -eq "'") {
      $q = $c
      [void]$sb.Append($q); [void]$sb.Append($q)
      $i++
      while ($i -lt $n) {
        $d = $Text[$i]
        if ($d -eq '\' -and ($i + 1) -lt $n) { $i += 2; continue }
        $i++
        if ($d -eq $q -or $d -eq "`n") { break }
      }
      continue
    }
    [void]$sb.Append($c)
    $i++
  }
  return $sb.ToString()
}

# Собирает операторы верхнего уровня (заканчиваются ";" на нулевой глубине
# скобок); тела функций/структур и директивы препроцессора пропускаются
function Get-TopLevelStatements {
  param([string]$Code)

  $result = New-Object 'System.Collections.Generic.List[string]'
  $stmt = New-Object System.Text.StringBuilder
  $depth = 0
  $lineStart = $true
  $i = 0
  $n = $Code.Length

  while ($i -lt $n) {
    $c = $Code[$i]

    if ($lineStart) {
      $j = $i
      while ($j -lt $n -and ($Code[$j] -eq ' ' -or $Code[$j] -eq "`t")) { $j++ }
      if ($j -lt $n -and $Code[$j] -eq '#') {
        while ($j -lt $n -and $Code[$j] -ne "`n") { $j++ }
        $i = $j + 1
        $lineStart = $true
        continue
      }
      $lineStart = $false
    }
    if ($c -eq "`n") { $lineStart = $true }

    if ($c -eq '{') {
      if ($depth -eq 0) {
        # "{...}" после "=" - инициализатор (часть объявления), иначе тело
        if ($stmt.ToString() -match '=') { [void]$stmt.Append($c) } else { [void]$stmt.Clear() }
        $depth = 1
      } else {
        $depth++
        if ($stmt.Length -gt 0) { [void]$stmt.Append($c) }
      }
      $i++
      continue
    }
    if ($c -eq '}') {
      if ($depth -gt 0) {
        $depth--
        if ($stmt.Length -gt 0) { [void]$stmt.Append($c) }
      }
      $i++
      continue
    }
    if ($depth -eq 0) {
      if ($c -eq ';') {
        $t = ($stmt.ToString() -replace '\s+', ' ').Trim()
        if ($t) { $result.Add($t) }
        [void]$stmt.Clear()
      } else {
        [void]$stmt.Append($c)
      }
    } elseif ($stmt.Length -gt 0) {
      [void]$stmt.Append($c)
    }
    $i++
  }
  return $result
}

# Делит текст по разделителю, не заходя внутрь (), [] и {}
function Get-SplitTopLevel {
  param([string]$Text, [char]$Sep)

  $parts = New-Object 'System.Collections.Generic.List[string]'
  $sb = New-Object System.Text.StringBuilder
  $d = 0
  foreach ($ch in $Text.ToCharArray()) {
    if ($ch -eq '(' -or $ch -eq '[' -or $ch -eq '{') { $d++ }
    if ($ch -eq ')' -or $ch -eq ']' -or $ch -eq '}') { $d-- }
    if ($ch -eq $Sep -and $d -eq 0) { $parts.Add($sb.ToString()); [void]$sb.Clear(); continue }
    [void]$sb.Append($ch)
  }
  $parts.Add($sb.ToString())
  return $parts
}

# Имена типов (typedef/struct/enum/union/class/using), объявленных в .ino
function Get-InoTypeNames {
  param([string]$Code)

  $names = New-Object 'System.Collections.Generic.HashSet[string]'
  $rx = [regex]'(?m)^[ \t]*(?:typedef\s+)?(?:struct|enum|union|class)\b'
  foreach ($m in $rx.Matches($Code)) {
    $brace = $Code.IndexOf('{', $m.Index)
    if ($brace -lt 0) { continue }
    $semi = $Code.IndexOf(';', $m.Index)
    if ($semi -ge 0 -and $semi -lt $brace) { continue }
    $d = 0
    $end = -1
    for ($k = $brace; $k -lt $Code.Length; $k++) {
      if ($Code[$k] -eq '{') { $d++ }
      elseif ($Code[$k] -eq '}') {
        $d--
        if ($d -eq 0) { $end = $k; break }
      }
    }
    if ($end -lt 0) { continue }
    $tail = $Code.Substring($end + 1)
    $mm = [regex]::Match($tail, '^\s*([A-Za-z_]\w*)\s*;')
    if ($mm.Success) { [void]$names.Add($mm.Groups[1].Value) }
  }
  foreach ($m in [regex]::Matches($Code, '(?m)^[ \t]*(?:typedef\s+)?(?:struct|enum|union|class)\s+([A-Za-z_]\w*)')) {
    [void]$names.Add($m.Groups[1].Value)
  }
  foreach ($m in [regex]::Matches($Code, '(?m)^[ \t]*using\s+([A-Za-z_]\w*)\s*=')) {
    [void]$names.Add($m.Groups[1].Value)
  }
  return $names
}

# Объявления переменных из операторов верхнего уровня: "тип имя[размер]".
# static/extern/typedef и объявления с вызовом конструктора пропускаются.
function Get-VariableDeclarations {
  param([string[]]$Statements)

  $res = New-Object 'System.Collections.Generic.List[string]'
  foreach ($s in $Statements) {
    if ($s -notmatch '^[A-Za-z_]') { continue }
    if ($s -match '^(typedef|using|template|namespace|struct|enum|union|class|static|extern)\b') { continue }
    if ($s -match '\(') { continue }
    $s2 = ($s -replace '\bPROGMEM\b', ' ') -replace '\s+', ' '
    $parts = Get-SplitTopLevel -Text $s2 -Sep ','
    $typeText = $null
    $out = @()
    foreach ($p in $parts) {
      $declPart = ($p -split '=')[0].Trim()
      $nm = [regex]::Match($declPart, '([A-Za-z_]\w*)\s*(\[[^\]]*\])?\s*$')
      if (-not $nm.Success) { $out = @(); break }
      if ($null -eq $typeText) {
        $typeText = $declPart.Substring(0, $nm.Index).Trim()
        if (-not $typeText) { $out = @(); break }
      }
      $out += ('{0} {1}{2}' -f $typeText, $nm.Groups[1].Value, $nm.Groups[2].Value)
    }
    foreach ($o in $out) { $res.Add($o) }
  }
  return $res
}

# True, если в тексте встречается имя типа, объявленного прямо в .ino
function Test-UsesInoType {
  param([string]$Text, [System.Collections.Generic.HashSet[string]]$Types)

  foreach ($t in $Types) {
    if ($Text -match ('\b' + [regex]::Escape($t) + '\b')) { return $true }
  }
  return $false
}

# ---------------------------------------------------------------------------
# Заголовок с прототипами функций скетча
#
# arduino-cli склеивает все .ino в один <ИмяСкетча>.ino.cpp и вставляет в начало
# прототипы функций. Arduino IDE показывает их во всех .ino - отсюда автодополнение
# и проверка вызовов "чужих" функций. cpptools так не умеет, поэтому берём готовый
# блок из склеенного файла и подключаем его через forcedInclude к каждому TU.
# ---------------------------------------------------------------------------
$prototypeCount = 0
$externCount = 0
$extraDefineCount = 0
$defaultArgsCount = 0
$missingCount = 0

if (-not $NoPrototypes) {
  $inoCpp = Get-ChildItem -LiteralPath (Join-Path $buildDir 'sketch') -Filter '*.ino.cpp' -ErrorAction SilentlyContinue |
            Select-Object -First 1

  if (-not $inoCpp) {
    Write-Warning "Не найден sketch\*.ino.cpp в $buildDir - IntelliSense будет без прототипов функций скетча"
  } else {
    $localIncludes  = New-Object 'System.Collections.Generic.List[string]'
    $preludeDefines = New-Object 'System.Collections.Generic.List[string]'
    $prototypes     = New-Object 'System.Collections.Generic.List[string]'
    $inPrototypes   = $false

    foreach ($line in (Get-Content -LiteralPath $inoCpp.FullName -Encoding UTF8)) {
      $trim = $line.Trim()
      if ($trim -eq '' -or $trim -like '#line*') { continue }

      if (-not $inPrototypes) {
        # преамбула: #define и #include "..." из начала главного .ino (до прототипов)
        if ($trim -match '^#include\s+"([^"]+)"') {
          $local = $Matches[1]
          if ((Test-Path -LiteralPath (Join-Path $sketchDir $local)) -and -not $localIncludes.Contains($local)) {
            $localIncludes.Add($local)
          }
          continue
        }
        if ($trim -match '^#define\s') {
          $preludeDefines.Add(($trim -replace '\s//.*$', ''))
          continue
        }
      }

      if ($trim -match '^[A-Za-z_][^\r\n]*\)\s*;\s*$' -and $trim -notmatch '^(if|for|while|switch|return)\b') {
        $inPrototypes = $true
        $prototypes.Add($trim)
        continue
      }

      # первая же строка, не являющаяся прототипом, означает конец блока прототипов
      if ($inPrototypes) { break }
    }

    # Заголовки подключаются только из преамбулы главного .ino: остальные (heart.h,
    # mario.h, weather.h, ...) используют типы, объявленные прямо в .ino (animation_t),
    # и в начале TU их подключать нельзя.
    if ($prototypes.Count -eq 0) {
      Write-Warning "В $($inoCpp.Name) не найден блок прототипов - IntelliSense будет без прототипов функций скетча"
    } else {
      # Заголовки скетча подключаются к каждому .ino, поэтому без #pragma once
      # TU главного .ino получит redefinition при IntelliSense
      foreach ($h in (Get-ChildItem -LiteralPath $sketchDir -Filter *.h -ErrorAction SilentlyContinue)) {
        $hText = Get-Content -LiteralPath $h.FullName -Raw -Encoding UTF8
        if ($hText -notmatch '(?m)^\s*#pragma\s+once') {
          Write-Warning "В $($h.Name) нет #pragma once - добавьте его, иначе прототипы в forcedInclude сломают IntelliSense главного .ino"
        }
      }

      if (-not (Test-Path -LiteralPath $intellisenseDir)) { New-Item -ItemType Directory -Force -Path $intellisenseDir | Out-Null }

      # --- объявления из .ino: extern-переменные, макросы, недостающие прототипы ---
      $inoFiles = @(Get-ChildItem -LiteralPath $sketchDir -Filter *.ino -File -ErrorAction SilentlyContinue | Sort-Object Name)
      $rawText = @{}
      foreach ($f in (Get-ChildItem -LiteralPath $sketchDir -File -ErrorAction SilentlyContinue |
                      Where-Object { @('.ino', '.h', '.hpp') -contains $_.Extension.ToLower() })) {
        $rawText[$f.Name] = Get-Content -LiteralPath $f.FullName -Raw -Encoding UTF8
      }

      # порядок склейки .ino (по маркерам #line N "файл" в .ino.cpp)
      $inoOrder = @{}
      $orderIdx = 0
      foreach ($line in (Get-Content -LiteralPath $inoCpp.FullName -Encoding UTF8)) {
        if ($line -match '^#(?:line\s+|\s+)\d+\s+"([^"]+)"') {
          $nm = [System.IO.Path]::GetFileName($Matches[1])
          if (-not $inoOrder.ContainsKey($nm)) { $inoOrder[$nm] = $orderIdx; $orderIdx++ }
        }
      }

      $cleanCode = @{}
      $inoTypes = New-Object 'System.Collections.Generic.HashSet[string]'
      foreach ($f in $inoFiles) {
        $cleanCode[$f.Name] = Remove-CodeNoise -Text $rawText[$f.Name]
        foreach ($t in (Get-InoTypeNames -Code $cleanCode[$f.Name])) { [void]$inoTypes.Add($t) }
      }

      # все #define из .ino (первое определение по алфавиту файлов): часть из них
      # понадобится ниже для объявлений, перенесенных в заголовок
      $inoMacroDefs = @{}
      foreach ($f in $inoFiles) {
        foreach ($m in [regex]::Matches($cleanCode[$f.Name], '(?m)^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)(\([^)]*\))?[ \t]*(.*)$')) {
          $nm = $m.Groups[1].Value
          if (-not $inoMacroDefs.ContainsKey($nm)) { $inoMacroDefs[$nm] = $m.Value.Trim() }
        }
      }

      # #define из .ino, чье имя встречается в .ino, склеиваемом позже (иначе макрос
      # в сборке не виден и его перенос в заголовок только навредит)
      $extraDefines = New-Object 'System.Collections.Generic.List[string]'
      $macroKnown = New-Object 'System.Collections.Generic.HashSet[string]'
      # имена макросов, которые уже есть в заголовке (prelude + extraDefines)
      $macroEmitted = New-Object 'System.Collections.Generic.HashSet[string]'
      foreach ($d in $preludeDefines) {
        if ($d -match '^#define\s+([A-Za-z_]\w*)') {
          [void]$macroKnown.Add($Matches[1])
          [void]$macroEmitted.Add($Matches[1])
        }
      }
      foreach ($f in $inoFiles) {
        $ownerPos = if ($inoOrder.ContainsKey($f.Name)) { $inoOrder[$f.Name] } else { [int]::MaxValue }
        foreach ($m in [regex]::Matches($cleanCode[$f.Name], '(?m)^[ \t]*#[ \t]*define[ \t]+([A-Za-z_]\w*)(\([^)]*\))?[ \t]*(.*)$')) {
          $nm = $m.Groups[1].Value
          if ($macroKnown.Contains($nm)) { continue }
          [void]$macroKnown.Add($nm)
          foreach ($g in $inoFiles) {
            if ($g.Name -eq $f.Name) { continue }
            $gPos = if ($inoOrder.ContainsKey($g.Name)) { $inoOrder[$g.Name] } else { -1 }
            if ($gPos -le $ownerPos) { continue }
            if ($rawText[$g.Name] -match ('\b' + [regex]::Escape($nm) + '\b')) {
              $extraDefines.Add($m.Value.Trim())
              [void]$macroEmitted.Add($nm)
              break
            }
          }
        }
      }

      # прототипы с аргументами по умолчанию: default-аргумент есть только в .ino
      $defaultArgsProtos = New-Object 'System.Collections.Generic.List[string]'
      foreach ($f in $inoFiles) {
        foreach ($m in [regex]::Matches($rawText[$f.Name], '(?m)^[A-Za-z_][^\r\n;{}#]*\([^\r\n;{}]*=[^\r\n;{}]*\)\s*;')) {
          $t = $m.Value.Trim()
          if (-not $prototypes.Contains($t) -and -not $defaultArgsProtos.Contains($t)) { $defaultArgsProtos.Add($t) }
        }
      }

      # прототипы функций, которых нет в блоке arduino-cli (например, с параметром -
      # указателем на функцию); прототипы с типами из .ino пропускаются
      $protoNames = New-Object 'System.Collections.Generic.HashSet[string]'
      foreach ($p in $prototypes) {
        $mm = [regex]::Match($p, '([A-Za-z_]\w*)\s*\(')
        if ($mm.Success) { [void]$protoNames.Add($mm.Groups[1].Value) }
      }
      $missingProtos = New-Object 'System.Collections.Generic.List[string]'
      $missingSeen = New-Object 'System.Collections.Generic.HashSet[string]'
      foreach ($f in $inoFiles) {
        foreach ($m in [regex]::Matches($rawText[$f.Name], '(?m)^(?!static\b)[A-Za-z_][^\r\n;{}#]*\b([A-Za-z_]\w*)\s*\([^\r\n;{}]*\)[^\r\n;{}]*\{\s*$')) {
          $nm = $m.Groups[1].Value
          if ($protoNames.Contains($nm) -or -not $missingSeen.Add($nm)) { continue }
          $stmt = ($m.Value -replace '\{\s*$', '').Trim() + ';'
          if (Test-UsesInoType -Text $stmt -Types $inoTypes) { continue }
          $missingProtos.Add($stmt)
        }
      }

      # глобальные переменные, определенные в .ino; при нескольких определениях
      # одного имени (ветви #if) берется последнее - активна обычно она
      $externByVar = [ordered]@{}
      foreach ($f in $inoFiles) {
        $stmts = Get-TopLevelStatements -Code $cleanCode[$f.Name]
        foreach ($d in (Get-VariableDeclarations -Statements $stmts)) {
          $nm = [regex]::Match($d, '([A-Za-z_]\w*)\s*(\[[^\]]*\])?\s*$').Groups[1].Value
          $externByVar[$nm] = $d
        }
      }
      $externDecls = New-Object 'System.Collections.Generic.List[string]'
      foreach ($nm in ($externByVar.Keys | Sort-Object)) {
        if (Test-UsesInoType -Text $externByVar[$nm] -Types $inoTypes) { continue }
        $externDecls.Add($externByVar[$nm])
      }

      # #define, определенный в том же .ino, что и перенесенное в заголовок
      # объявление (например, extern uint8_t ballColors[WORMS_AMOUNT_MAX] из
      # effects.ino). В сборке макрос виден - он в склейке выше объявления, - а в
      # заголовке нет, поэтому его определение тоже переносим. Повторяем, пока
      # находятся макросы, используемые в определениях уже перенесенных макросов.
      $scanText = (@($prototypes) + @($defaultArgsProtos) + @($missingProtos) + @($externDecls)) -join "`n"
      $macroAdded = $true
      while ($macroAdded) {
        $macroAdded = $false
        foreach ($nm in @($inoMacroDefs.Keys)) {
          if ($macroEmitted.Contains($nm)) { continue }
          if ($scanText -notmatch ('\b' + [regex]::Escape($nm) + '\b')) { continue }
          $def = $inoMacroDefs[$nm]
          [void]$macroEmitted.Add($nm)
          $extraDefines.Add($def)
          $scanText = $scanText + "`n" + $def
          $macroAdded = $true
        }
      }

      $sb = New-Object System.Text.StringBuilder
      [void]$sb.AppendLine('#pragma once')
      [void]$sb.AppendLine('// ============================================================================')
      [void]$sb.AppendLine('//  АВТОМАТИЧЕСКИ СГЕНЕРИРОВАННЫЙ ФАЙЛ (tools\vscode_intellisense.ps1)')
      [void]$sb.AppendLine('//  НЕ РЕДАКТИРОВАТЬ - перезаписывается при каждом запуске скрипта.')
      [void]$sb.AppendLine('//')
      [void]$sb.AppendLine('//  Подключается к каждому TU через forcedInclude и повторяет то, что')
      [void]$sb.AppendLine("//  arduino-cli делает с $($inoCpp.Name):")
      [void]$sb.AppendLine('//    * #define и #include из начала главного .ino')
      [void]$sb.AppendLine('//    * #define из .ino, используемые в других .ino и в объявлениях ниже')
      [void]$sb.AppendLine('//    * extern-объявления глобальных переменных из .ino')
      [void]$sb.AppendLine('//    * прототипы всех функций скетча (в т.ч. с default-аргументами)')
      [void]$sb.AppendLine('// ============================================================================')
      [void]$sb.AppendLine('')
      foreach ($d in $preludeDefines) { [void]$sb.AppendLine($d) }
      if ($preludeDefines.Count -gt 0) { [void]$sb.AppendLine('') }
      if ($extraDefines.Count -gt 0) {
        [void]$sb.AppendLine('// #define из .ino, используемые в других .ino и в объявлениях ниже')
        foreach ($d in $extraDefines) { [void]$sb.AppendLine($d) }
        [void]$sb.AppendLine('')
      }
      foreach ($inc in $localIncludes) { [void]$sb.AppendLine(('#include "{0}"' -f $inc)) }
      [void]$sb.AppendLine('')
      if ($externDecls.Count -gt 0) {
        [void]$sb.AppendLine('// Глобальные переменные скетча (определены в .ino)')
        foreach ($e in $externDecls) { [void]$sb.AppendLine(('extern {0};' -f $e)) }
        [void]$sb.AppendLine('')
      }
      [void]$sb.AppendLine('// Прототипы функций скетча')
      foreach ($p in $prototypes) { [void]$sb.AppendLine($p) }
      if ($defaultArgsProtos.Count -gt 0) {
        [void]$sb.AppendLine('')
        [void]$sb.AppendLine('// Прототипы с аргументами по умолчанию')
        foreach ($p in $defaultArgsProtos) { [void]$sb.AppendLine($p) }
      }
      if ($missingProtos.Count -gt 0) {
        [void]$sb.AppendLine('')
        [void]$sb.AppendLine('// Прототипы функций, которых нет в блоке прототипов arduino-cli')
        foreach ($p in $missingProtos) { [void]$sb.AppendLine($p) }
      }

      [System.IO.File]::WriteAllText($protoHeaderPath, $sb.ToString(), (New-Object System.Text.UTF8Encoding($false)))
      $prototypeCount  = $prototypes.Count
      $externCount     = $externDecls.Count
      $extraDefineCount = $extraDefines.Count
      $defaultArgsCount = $defaultArgsProtos.Count
      $missingCount    = $missingProtos.Count
    }
  }
}

if ($prototypeCount -gt 0) { $forcedInclude += $protoHeaderPath }

$newConfig = [ordered]@{
  name             = 'Arduino'
  includePath      = @($includeSet)
  forcedInclude    = @($forcedInclude)
  compilerPath     = $compiler
  compilerArgs     = @($compilerArgs)
  defines          = @($defineSet)
  cStandard        = $cStandard
  cppStandard      = $cppStandard
  intelliSenseMode = 'gcc-x64'
  # Индексация символов только по файлам скетча (иначе tag parser обходит все библиотеки)
  browse           = [ordered]@{
    path                          = @($sketchGlob)
    limitSymbolsToIncludedHeaders = $true
  }
}

# Сохраняем пользовательские конфигурации, если они есть; конфигурацию "Arduino" обновляем
$otherConfigs = @()
if (Test-Path -LiteralPath $cppPropsPath) {
  try {
    $existing = Get-Content -LiteralPath $cppPropsPath -Raw -Encoding UTF8 | ConvertFrom-Json
    if ($existing -and $existing.configurations) {
      $otherConfigs = @($existing.configurations | Where-Object { $_.name -ne 'Arduino' })
    }
  } catch { Write-Warning "Существующий c_cpp_properties.json не прочитан и будет перезаписан: $_" }
}

if (-not (Test-Path -LiteralPath $vscodeDir)) { New-Item -ItemType Directory -Force -Path $vscodeDir | Out-Null }

$out = [ordered]@{
  configurations = @($newConfig) + $otherConfigs
  version        = 4
}
$json = $out | ConvertTo-Json -Depth 6
# UTF-8 без BOM (Set-Content -Encoding UTF8 в Windows PowerShell 5.1 пишет BOM)
[System.IO.File]::WriteAllText($cppPropsPath, $json, (New-Object System.Text.UTF8Encoding($false)))

Write-Host ''
Write-Host "Готово: $cppPropsPath"
Write-Host ("  конфигурация 'Arduino': includePath={0}, defines={1}, compiler={2}" -f $includeSet.Count, $defineSet.Count, $compiler)
Write-Host ("  std: C={0}, C++={1}; forcedInclude={2}" -f $cStandard, $cppStandard, ($forcedInclude -join '; '))
Write-Host ("  библиотек ядра добавлено по заголовкам скетча: {0}" -f $coreLibIncludes)
if ($prototypeCount -gt 0) {
  Write-Host ("  прототипы функций скетча: {0} шт. -> {1}" -f $prototypeCount, $protoHeaderPath)
  Write-Host ("  из .ino дополнительно: extern-переменных {0}, #define {1}, прототипов с default-аргументами {2}, прототипов вне блока arduino-cli {3}" -f `
    $externCount, $extraDefineCount, $defaultArgsCount, $missingCount)
} else {
  Write-Host '  прототипы функций скетча: не добавлены (-NoPrototypes или не найден .ino.cpp)'
}
