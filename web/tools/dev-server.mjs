#!/usr/bin/env node
/**
 * Локальный сервер для отладки Web-интерфейса без выгрузки файлов в контроллер.
 *
 * Статические файлы берутся из папки, подготовленной для файловой системы контроллера
 * (по умолчанию firmware/LedPanelWiFi_v1.14/data/web), и отдаются по тем же правилам,
 * что и прошивкой (ESPAsyncWebServer, AsyncStaticWebHandler, _tryGzipFirst = true):
 *   - для запрошенного пути сначала ищется файл с расширением .gz;
 *   - если он есть - отдаётся он, с заголовком Content-Encoding: gzip и типом содержимого
 *     по имени БЕЗ .gz (например a/l/rus.json.gz -> application/json);
 *   - если .gz нет - отдаётся обычный файл;
 *   - для пути "/" (и любого пути, оканчивающегося на "/") добавляется index.html.
 *
 * Всё, чего нет в локальной папке, проксируется на устройство (по умолчанию 192.168.0.98):
 *   - WebSocket  /ws       (туннель TCP после HTTP Upgrade);
 *   - POST /               (загрузка файлов из Web-интерфейса на устройство);
 *   - любые GET/HEAD       (например /a/txt/0 - тексты бегущей строки, /a/eeprom_0xXX.hex - бэкап настроек).
 *
 * Запуск:  node tools/dev-server.mjs [--port 8080] [--host 127.0.0.1]
 *                                   [--device 192.168.0.98] [--root <папка>] [--no-proxy]
 */

import http from 'node:http';
import net from 'node:net';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const toolsDir = path.dirname(fileURLToPath(import.meta.url));
const webDir = path.resolve(toolsDir, '..');
const repoRoot = path.resolve(webDir, '..');

// ------------------------------- параметры запуска -------------------------------

const args = process.argv.slice(2);

function argValue(name, defaultValue) {
  const idx = args.indexOf(name);
  if (idx < 0) return defaultValue;
  const value = args[idx + 1];
  return (value !== undefined && !value.startsWith('--')) ? value : defaultValue;
}

const hasFlag = (name) => args.includes(name);

const listenPort = Number(argValue('--port', '8080'));
const listenHost = argValue('--host', '127.0.0.1');
const staticRoot = path.resolve(argValue('--root', path.join(repoRoot, 'firmware', 'LedPanelWiFi_v1.14', 'data', 'web')));
const proxyEnabled = !hasFlag('--no-proxy');

// Адрес устройства: "192.168.0.98" или "192.168.0.98:8080"
const deviceSpec = argValue('--device', '192.168.0.98');
const deviceColon = deviceSpec.lastIndexOf(':');
const deviceHost = deviceColon > 0 ? deviceSpec.slice(0, deviceColon) : deviceSpec;
const devicePort = deviceColon > 0 ? Number(deviceSpec.slice(deviceColon + 1)) : 80;

// ------------------------------- вспомогательное -------------------------------

const pad2 = (n) => String(n).padStart(2, '0');

function stamp() {
  const d = new Date();
  return `${pad2(d.getHours())}:${pad2(d.getMinutes())}:${pad2(d.getSeconds())}`;
}

function log(kind, status, method, urlPath, extra = '') {
  const parts = [`[${stamp()}]`, kind.padEnd(6), String(status).padEnd(3), method.padEnd(4), urlPath];
  if (extra) parts.push(extra);
  console.log(parts.join(' '));
}

// Типы содержимого - как в ESPAsyncWebServer (AsyncFileResponse::_setContentTypeFromPath)
const MIME_BY_EXTENSION = {
  '.html': 'text/html',
  '.htm': 'text/html',
  '.css': 'text/css',
  '.js': 'text/javascript',
  '.mjs': 'text/javascript',
  '.json': 'application/json',
  '.png': 'image/png',
  '.ico': 'image/x-icon',
  '.svg': 'image/svg+xml',
  '.jpg': 'image/jpeg',
  '.jpeg': 'image/jpeg',
  '.webp': 'image/webp',
  '.avif': 'image/avif',
  '.gif': 'image/gif',
  '.woff2': 'font/woff2',
  '.woff': 'font/woff',
  '.ttf': 'font/ttf',
  '.xml': 'text/xml',
  '.pdf': 'application/pdf',
  '.mp4': 'video/mp4',
  '.opus': 'audio/opus',
  '.webm': 'video/webm',
  '.txt': 'text/plain',
};

const contentTypeFor = (fileName) => MIME_BY_EXTENSION[path.extname(fileName).toLowerCase()] ?? 'application/octet-stream';

// Заголовки, которые нельзя передавать "как есть" при проксировании (hop-by-hop)
const HOP_BY_HOP = new Set([
  'connection',
  'keep-alive',
  'proxy-authenticate',
  'proxy-authorization',
  'te',
  'trailer',
  'transfer-encoding',
  'upgrade',
]);

const isFile = (filePath) => {
  try {
    return fs.statSync(filePath).isFile();
  } catch {
    return false;
  }
};

// ------------------------------- статика -------------------------------

/**
 * Ищет файл в локальной папке по правилам прошивки.
 * Возвращает { rel, file, gzip } либо null, если локально ничего нет.
 */
function resolveStatic(requestPath) {
  let decoded;
  try {
    decoded = decodeURIComponent(requestPath);
  } catch {
    return null;
  }

  if (decoded.includes('\0')) return null;

  // В Web-интерфейсе встречаются пути с двойным слэшем (getFile('/a/texts.txt') собирает
  // URL как `http://${host}/${fileName}`), поэтому пустые сегменты отбрасываются.
  const segments = decoded.split('/').filter((s) => s.length > 0 && s !== '.');
  if (segments.includes('..')) return null;

  if (segments.length === 0 || decoded.endsWith('/')) segments.push('index.html');

  const rel = segments.join('/');
  const abs = path.join(staticRoot, ...segments);
  if (abs !== staticRoot && !abs.startsWith(staticRoot + path.sep)) return null;

  const gz = abs + '.gz';
  if (isFile(gz)) return { rel, file: gz, gzip: true };
  if (isFile(abs)) return { rel, file: abs, gzip: false };
  return null;
}

function serveStaticFile(req, res, found) {
  let size;
  try {
    size = fs.statSync(found.file).size;
  } catch {
    sendText(res, 500, 'Не удалось прочитать файл');
    return;
  }

  const headers = {
    'Content-Type': contentTypeFor(found.rel),
    'Content-Length': size,
    'Cache-Control': 'no-store',
    'Access-Control-Allow-Origin': '*',
  };
  if (found.gzip) headers['Content-Encoding'] = 'gzip';

  res.writeHead(200, headers);
  log('static', 200, req.method, req.url, found.gzip ? `(gzip) ${found.rel}` : found.rel);

  if (req.method === 'HEAD') {
    res.end();
    return;
  }

  const stream = fs.createReadStream(found.file);
  stream.on('error', () => res.destroy());
  stream.pipe(res);
}

// ------------------------------- проксирование HTTP -------------------------------

function sendText(res, status, text) {
  if (res.headersSent) {
    res.destroy();
    return;
  }
  const body = Buffer.from(text, 'utf8');
  res.writeHead(status, {
    'Content-Type': 'text/plain; charset=utf-8',
    'Content-Length': body.length,
    'Access-Control-Allow-Origin': '*',
  });
  res.end(body);
}

function proxyHttp(req, res, urlPath) {
  const headers = {};
  for (const [name, value] of Object.entries(req.headers)) {
    if (value === undefined) continue;
    if (HOP_BY_HOP.has(name.toLowerCase())) continue;
    headers[name.toLowerCase()] = value;
  }
  headers['host'] = devicePort === 80 ? deviceHost : `${deviceHost}:${devicePort}`;

  const proxyReq = http.request(
    { host: deviceHost, port: devicePort, method: req.method, path: urlPath, headers },
    (proxyRes) => {
      const responseHeaders = {};
      for (const [name, value] of Object.entries(proxyRes.headers)) {
        if (value === undefined) continue;
        if (HOP_BY_HOP.has(name)) continue;
        responseHeaders[name] = value;
      }
      if (!responseHeaders['access-control-allow-origin']) responseHeaders['access-control-allow-origin'] = '*';

      res.writeHead(proxyRes.statusCode ?? 502, responseHeaders);
      log('proxy', proxyRes.statusCode ?? 502, req.method, urlPath);
      proxyRes.pipe(res);
      proxyRes.on('error', () => res.destroy());
    }
  );

  proxyReq.setTimeout(15000, () => proxyReq.destroy(new Error('таймаут ожидания ответа устройства')));
  proxyReq.on('error', (err) => {
    log('proxy', 502, req.method, urlPath, `ошибка: ${err.code ?? err.message}`);
    sendText(res, 502, `Устройство ${deviceHost}:${devicePort} недоступно (${err.code ?? err.message})`);
  });

  req.pipe(proxyReq);
  req.on('error', () => proxyReq.destroy());
}

// ------------------------------- http-сервер -------------------------------

if (!fs.existsSync(staticRoot)) {
  console.error(`Не найдена папка со статикой: ${staticRoot}`);
  console.error('Соберите Web-интерфейс: node tools/pack-web.mjs (см. tools/README.md)');
  process.exit(1);
}

const server = http.createServer((req, res) => {
  const rawUrl = req.url ?? '/';
  const queryIndex = rawUrl.indexOf('?');
  const rawPath = queryIndex >= 0 ? rawUrl.slice(0, queryIndex) : rawUrl;
  const search = queryIndex >= 0 ? rawUrl.slice(queryIndex) : '';

  // Preflight CORS - как server.on("/", HTTP_OPTIONS) в прошивке
  if (req.method === 'OPTIONS') {
    res.writeHead(204, {
      'Access-Control-Allow-Origin': '*',
      'Access-Control-Allow-Methods': 'PUT,POST,GET,OPTIONS',
      'Access-Control-Allow-Headers': 'Accept, Content-Type, FileSize',
      'Access-Control-Allow-Credentials': 'false',
    });
    res.end();
    log('cors', 204, req.method, rawPath);
    return;
  }

  if (req.method === 'GET' || req.method === 'HEAD') {
    const found = resolveStatic(rawPath);
    if (found) {
      serveStaticFile(req, res, found);
      return;
    }
  }

  if (!proxyEnabled) {
    sendText(res, 404, `File Not Found\nURI: ${rawUrl}`);
    log('static', 404, req.method, rawPath);
    return;
  }

  proxyHttp(req, res, rawPath.replace(/\/{2,}/g, '/') + search);
});

// ------------------------------- WebSocket-туннель -------------------------------

server.on('upgrade', (req, socket, head) => {
  const urlPath = (req.url ?? '/').replace(/\/{2,}/g, '/');

  if (!proxyEnabled) {
    socket.end('HTTP/1.1 503 Service Unavailable\r\nConnection: close\r\n\r\n');
    log('ws', 503, 'WS', urlPath);
    return;
  }

  const target = net.connect(devicePort, deviceHost);
  let closed = false;
  const closeBoth = () => {
    if (closed) return;
    closed = true;
    target.destroy();
    socket.destroy();
  };

  target.on('connect', () => {
    // Пересылаем исходный запрос устройства, подменив только Host
    const lines = [`${req.method} ${urlPath} HTTP/1.1`];
    for (let i = 0; i < req.rawHeaders.length; i += 2) {
      const name = req.rawHeaders[i];
      if (name.toLowerCase() === 'host') continue;
      lines.push(`${name}: ${req.rawHeaders[i + 1]}`);
    }
    lines.push(`Host: ${devicePort === 80 ? deviceHost : `${deviceHost}:${devicePort}`}`);

    target.write(lines.join('\r\n') + '\r\n\r\n');
    if (head && head.length > 0) target.write(head);

    socket.pipe(target);
    target.pipe(socket);
    log('ws', 101, 'WS', urlPath, `-> ${deviceHost}:${devicePort}`);
  });

  target.on('error', (err) => {
    log('ws', 502, 'WS', urlPath, `ошибка: ${err.code ?? err.message}`);
    closeBoth();
  });
  target.on('close', closeBoth);
  socket.on('error', closeBoth);
  socket.on('close', closeBoth);
});

server.on('clientError', (err, socket) => {
  if (socket.writable) socket.end('HTTP/1.1 400 Bad Request\r\nConnection: close\r\n\r\n');
});

server.on('error', (err) => {
  if (err.code === 'EADDRINUSE') {
    console.error(`Порт ${listenPort} уже занят. Укажите другой: --port <номер>`);
  } else {
    console.error(`Ошибка сервера: ${err.code ?? err.message}`);
  }
  process.exit(1);
});

server.listen(listenPort, listenHost, () => {
  const shownHost = listenHost === '0.0.0.0' || listenHost === '127.0.0.1' ? 'localhost' : listenHost;
  console.log('Локальный сервер Web-интерфейса запущен');
  console.log(`  статика:    ${staticRoot}`);
  console.log(`  адрес:      http://${shownHost}:${listenPort}/  (слушается ${listenHost}:${listenPort})`);
  if (proxyEnabled) {
    console.log(`  устройство: ${deviceHost}:${devicePort}  (WebSocket /ws, POST / и всё, чего нет локально)`);
  } else {
    console.log('  проксирование отключено (--no-proxy)');
  }
  console.log('Остановка: Ctrl+C');
});

for (const signal of ['SIGINT', 'SIGTERM']) {
  process.on(signal, () => {
    server.close();
    process.exit(0);
  });
}
