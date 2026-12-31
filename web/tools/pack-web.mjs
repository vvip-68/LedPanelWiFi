#!/usr/bin/env node
/**
 * Сборка Web-интерфейса и подготовка файлов для файловой системы контроллера.
 *
 * Шаги:
 *   1. npm run build (Angular 19, конфигурация production по умолчанию) -> ./dist/browser;
 *   2. gzipper compress ./dist    -> рядом с каждым файлом появляется <имя>.gz;
 *   3. отфильтрованная копия      -> ../firmware/LedPanelWiFi_v1.14/data/web.
 *
 * Правила отбора (так собран каталог data/web в проекте):
 *   - a/txt/** (тексты бегущей строки, каталог FS_TEXT_STORAGE прошивки) и
 *     a/f/** (копия шрифта, которую Web-интерфейс не запрашивает) - не выгружаются;
 *   - уже сжатые форматы (.webp, .woff2) копируются как есть, их .gz отбрасывается;
 *   - все остальные файлы копируются только в сжатом виде (*.gz), исходники отбрасываются.
 *
 * Прошивка (ESPAsyncWebServer, AsyncStaticWebHandler, _tryGzipFirst = true) сама берёт
 * <путь>.gz, поэтому в data/web лежат только *.gz, плюс .webp и .woff2 без сжатия.
 *
 * Запуск: node tools/pack-web.mjs [--no-build] [--no-gzip] [--out <папка>] [--verbose]
 */

import fs from 'node:fs';
import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';

// ------------------------------- пути -------------------------------

const toolsDir = path.dirname(fileURLToPath(import.meta.url));
const webDir = path.resolve(toolsDir, '..');
const repoRoot = path.resolve(webDir, '..');
const distDir = path.join(webDir, 'dist', 'browser');
const gzipperBin = path.join(webDir, 'node_modules', 'gzipper', 'bin', 'index.js');
const defaultOutDir = path.join(repoRoot, 'firmware', 'LedPanelWiFi_v1.14', 'data', 'web');

// Каталоги, которые не выгружаются в файловую систему контроллера
const SKIP_DIRS = ['a/txt', 'a/f'];
// Расширения, содержимое которых уже сжато: копируются как есть, их .gz не нужен
const ALREADY_COMPRESSED = ['.webp', '.woff2'];
// Ориентир по объёму: раздел FS на разметках проекта - от 1.5 МБ (LittleFS, блок 4 КБ)
const FS_SIZE_HINT = 1500000;

// ------------------------------- параметры запуска -------------------------------

const args = process.argv.slice(2);

function argValue(name, defaultValue) {
  const idx = args.indexOf(name);
  if (idx < 0) return defaultValue;
  const value = args[idx + 1];
  return (value !== undefined && !value.startsWith('--')) ? value : defaultValue;
}

const hasFlag = (name) => args.includes(name);

const outDir = path.resolve(argValue('--out', defaultOutDir));
const doBuild = !hasFlag('--no-build');
const doGzip = !hasFlag('--no-gzip');
const verbose = hasFlag('--verbose');

// ------------------------------- вспомогательное -------------------------------

function fail(message) {
  console.error(`Ошибка: ${message}`);
  process.exit(1);
}

function kb(bytes) {
  return `${(bytes / 1024).toFixed(1)} КБ`;
}

function run(command, commandArgs, options = {}) {
  if (verbose) console.log(`> ${command} ${commandArgs.join(' ')}`);
  const result = spawnSync(command, commandArgs, { cwd: webDir, stdio: 'inherit', ...options });
  if (result.error) fail(`не удалось запустить "${command}": ${result.error.message}`);
  if (result.status !== 0) fail(`"${command} ${commandArgs.join(' ')}" завершилась с кодом ${result.status}`);
}

/** Список файлов каталога (пути относительно root, разделитель - системный). */
function walk(dir, root = dir) {
  const files = [];
  for (const entry of fs.readdirSync(dir, { withFileTypes: true })) {
    const full = path.join(dir, entry.name);
    if (entry.isDirectory()) files.push(...walk(full, root));
    else if (entry.isFile()) files.push(path.relative(root, full));
  }
  return files;
}

const toPosix = (relPath) => relPath.split(path.sep).join('/');

/** Файл относится к формату, содержимое которого уже сжато (.webp, .woff2). */
const isCompressedFormat = (rel) => ALREADY_COMPRESSED.some((ext) => rel.toLowerCase().endsWith(ext));

// ------------------------------- отбор файлов -------------------------------

/** Отбирает из dist/browser файлы, которые должны попасть в data/web. */
function collectArtifacts() {
  const keep = [];
  const skipped = { dirs: new Map(), raw: 0, gzOfCompressed: 0 };

  for (const relPath of walk(distDir)) {
    const rel = toPosix(relPath);

    const skipDir = SKIP_DIRS.find((dir) => rel === dir || rel.startsWith(dir + '/'));
    if (skipDir) {
      skipped.dirs.set(skipDir, (skipped.dirs.get(skipDir) ?? 0) + 1);
      continue;
    }

    const isGz = rel.endsWith('.gz');
    const base = isGz ? rel.slice(0, -'.gz'.length) : rel;
    const alreadyCompressed = isCompressedFormat(base);

    if (alreadyCompressed) {
      if (isGz) skipped.gzOfCompressed += 1;
      else keep.push(rel);
    } else if (isGz) {
      keep.push(rel);
    } else {
      skipped.raw += 1;
    }
  }

  keep.sort();
  return { keep, skipped };
}

/** Полностью перезаписывает выходной каталог отобранными файлами. */
function copyArtifacts(keep) {
  fs.rmSync(outDir, { recursive: true, force: true });
  fs.mkdirSync(outDir, { recursive: true });

  let totalBytes = 0;
  for (const rel of keep) {
    const from = path.join(distDir, ...rel.split('/'));
    const to = path.join(outDir, ...rel.split('/'));
    fs.mkdirSync(path.dirname(to), { recursive: true });
    fs.copyFileSync(from, to);
    totalBytes += fs.statSync(to).size;
  }
  return totalBytes;
}

/** Проверяет итоговый набор файлов и печатает сводку. */
function verifyArtifacts(keep, totalBytes) {
  const problems = [];

  if (!keep.includes('index.html.gz')) problems.push('нет index.html.gz');
  if (!keep.includes('favicon.ico.gz')) problems.push('нет favicon.ico.gz (index.html ссылается на favicon.ico)');

  for (const rel of keep) {
    if (SKIP_DIRS.some((dir) => rel === dir || rel.startsWith(dir + '/'))) {
      problems.push(`файл из пропущенного каталога: ${rel}`);
    }
    const isGz = rel.endsWith('.gz');
    const base = isGz ? rel.slice(0, -'.gz'.length) : rel;
    if (!isGz && !isCompressedFormat(base)) problems.push(`несжатый файл: ${rel}`);
    if (isGz && isCompressedFormat(base)) problems.push(`лишний .gz для уже сжатого формата: ${rel}`);
  }

  if (problems.length > 0) {
    console.error('Проверка результата не пройдена:');
    for (const problem of problems) console.error(`  - ${problem}`);
    process.exit(1);
  }

  console.log(`Готово: ${keep.length} файлов, ${kb(totalBytes)} (${totalBytes} байт)`);
  console.log(`  каталог: ${outDir}`);
  if (totalBytes > FS_SIZE_HINT) {
    console.warn(`  Внимание: больше ориентира ${kb(FS_SIZE_HINT)} - проверьте размер раздела LittleFS.`);
  }

  const groups = new Map();
  for (const rel of keep) {
    const dir = rel.includes('/') ? rel.slice(0, rel.lastIndexOf('/')) : '/';
    groups.set(dir, (groups.get(dir) ?? 0) + 1);
  }
  for (const [dir, count] of [...groups.entries()].sort((a, b) => a[0].localeCompare(b[0]))) {
    console.log(`  ${dir.padEnd(8)} ${count} файл(ов)`);
  }
  if (verbose) {
    for (const rel of keep) console.log(`    ${rel}`);
  }
}

// ------------------------------- шаги сборки -------------------------------

console.log('Шаг 1/3: сборка Web-интерфейса (npm run build)');
if (doBuild) {
  // npm на Windows - это npm.cmd, поэтому команда запускается через shell
  run('npm run build', [], { shell: process.platform === 'win32' });
} else {
  console.log('  пропущено (--no-build)');
}

const indexHtml = path.join(distDir, 'index.html');
if (!fs.existsSync(indexHtml)) fail(`не найден ${indexHtml} - сборка не выполнена`);

console.log('Шаг 2/3: сжатие gzip (gzipper)');
if (doGzip) {
  if (!fs.existsSync(gzipperBin)) fail('не найден gzipper - выполните "npm install" в папке web');
  const gzipArgs = [gzipperBin, 'compress'];
  if (verbose) gzipArgs.push('--verbose');
  gzipArgs.push('./dist');
  run(process.execPath, gzipArgs);
} else {
  console.log('  пропущено (--no-gzip)');
}

console.log('Шаг 3/3: отбор файлов для data/web');
const { keep, skipped } = collectArtifacts();
const totalBytes = copyArtifacts(keep);
verifyArtifacts(keep, totalBytes);

const skipParts = [...skipped.dirs.entries()].map(([dir, count]) => `${dir} - ${count}`);
if (skipped.raw > 0) skipParts.push(`несжатые исходники - ${skipped.raw}`);
if (skipped.gzOfCompressed > 0) skipParts.push(`.gz для уже сжатых форматов - ${skipped.gzOfCompressed}`);
if (skipParts.length > 0) console.log(`  не выгружено: ${skipParts.join(', ')}`);
