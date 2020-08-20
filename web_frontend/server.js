// 生成本地服务器

let express = require('express');
let {createProxyMiddleware: httpProxyMiddleware} = require('http-proxy-middleware');

let app = express();
let ip = process.argv[2] || '192.168.3.68'
let port = process.argv[3] || 80
let wsproxy = httpProxyMiddleware('/', {
    target: `http://${ip}`,
    changeOrigin: true,
    ws: true,
    logLevel: 'debug',
    router: {}
});

app.use(express.static(__dirname));
app.use(wsproxy);

/* 代理/api 如  http://localhost/api/v2/time  =>  http://192.168.3.68/api/time */

app.use('/api', httpProxyMiddleware({
    target: `http://${ip}`,
    changeOrigin: true
}))

app.use('/device_template', httpProxyMiddleware({
    target: `http://${ip}`,
    changeOrigin: true
}))

app.use('/upload', httpProxyMiddleware({
    target: `http://${ip}`,
    changeOrigin: true
}))

const server = app.listen(port, function(){
    console.log('服务器已启动 ' + port);
});

server.on("upgrade", wsproxy.upgrade);