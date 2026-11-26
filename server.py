import http.server
import socketserver
import subprocess
import json
import os

PORT = 8000

class UrduLangHandler(http.server.SimpleHTTPRequestHandler):
    def do_POST(self):
        if self.path == '/compile':
            length = int(self.headers.get('Content-Length', 0))
            body = self.rfile.read(length).decode('utf-8')
            data = json.loads(body)
            code = data.get('code', '')

            with open('temp_web.urdu', 'w', encoding='utf-8') as f:
                f.write(code)

            subprocess.run(['./build/urdulang', 'temp_web.urdu', 'output.json'],
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)

            result_json = '{}'
            if os.path.exists('output.json'):
                with open('output.json', 'r', encoding='utf-8') as f:
                    result_json = f.read()

            self.send_response(200)
            self.send_header('Content-Type', 'application/json')
            self.end_headers()
            self.wfile.write(result_json.encode('utf-8'))
        else:
            self.send_error(404)

with socketserver.TCPServer(("", PORT), UrduLangHandler) as httpd:
    print(f"UrduLang Live Visualizer running at: http://localhost:{PORT}/visualizer/")
    httpd.serve_forever()
