import requests
import json
import time
from flask import Flask, render_template_string, request, jsonify
import threading
import webbrowser
from datetime import datetime


class HuaweiCloudIoT:
    def __init__(self):
        # 配置参数
        self.region = "cn-east-3"
        self.domain_id = "1a2335c5e89e4e4283f141cda83b6b10"
        self.username = "cwx"
        self.password = "ance15763"
        self.project_id = "2b6adce7dadd4cc68dd5d9bb0779f091"
        self.instance_id = "c1c60919-d4a7-4d67-93ef-758d7dd3a98b"
        self.device_id = "68f77e1b0a9ab42ae586f88c_10086"

        # 应用侧域名（用于API调用）
        self.app_domain = "650f5c4ce1.st1.iotda-app.cn-east-3.myhuaweicloud.com"

        # Token缓存
        self.token = None
        self.token_expiry = None

    def get_token(self):
        """获取Token并缓存"""
        # 如果token存在且未过期，直接返回
        if self.token and self.token_expiry and time.time() < self.token_expiry:
            return self.token

        url = f"https://iam.{self.region}.myhuaweicloud.com/v3/auth/tokens"
        body = {
            "auth": {
                "identity": {
                    "methods": ["password"],
                    "password": {
                        "user": {
                            "name": self.username,
                            "password": self.password,
                            "domain": {"id": self.domain_id}
                        }
                    }
                },
                "scope": {
                    "project": {
                        "id": self.project_id
                    }
                }
            }
        }
        headers = {"Content-Type": "application/json"}

        try:
            response = requests.post(url, json=body, headers=headers, timeout=10)
            if response.status_code == 201:
                self.token = response.headers.get('X-Subject-Token')
                # Token通常有效期为24小时，我们设置为23小时避免过期
                self.token_expiry = time.time() + 23 * 3600
                print("✅ Token获取成功")
                return self.token
            else:
                print(f"❌ Token获取失败，状态码：{response.status_code}，响应：{response.text}")
                return None
        except Exception as e:
            print(f"❌ Token获取异常：{str(e)}")
            return None

    def get_headers(self):
        """获取请求头"""
        token = self.get_token()
        if not token:
            return None

        return {
            "Content-Type": "application/json",
            "X-Auth-Token": token,
            "Instance-Id": self.instance_id
        }

    def query_device_shadow(self):
        """查询设备影子"""
        print("查询设备影子...")
        headers = self.get_headers()
        if not headers:
            return None

        # 使用正确的设备影子API URL
        url = f"https://{self.app_domain}/v5/iot/{self.project_id}/devices/{self.device_id}/shadow"

        try:
            response = requests.get(url, headers=headers, timeout=10)
            print(f"状态码：{response.status_code}")

            if response.status_code == 200:
                data = response.json()
                print("✅ 查询设备影子成功")
                return data
            else:
                print(f"❌ 查询设备影子失败：{response.text}")
                return None

        except Exception as e:
            print(f"❌ 查询设备影子异常：{str(e)}")
            return None

    def query_device_info(self):
        """查询设备基本信息"""
        print("查询设备信息...")
        headers = self.get_headers()
        if not headers:
            return None

        # 使用正确的设备信息API URL
        url = f"https://e2e628fe3e.st1.iotda-app.cn-east-3.myhuaweicloud.com:443/v5/iot/2b6adce7dadd4cc68dd5d9bb0779f091/devices/68f77e1b0a9ab42ae586f88c_10086/shadow"

        try:
            response = requests.get(url, headers=headers, timeout=10)
            print(f"状态码：{response.status_code}")

            if response.status_code == 200:
                data = response.json()
                print("✅ 查询设备信息成功")
                return data
            else:
                print(f"❌ 查询设备信息失败：{response.text}")
                return None

        except Exception as e:
            print(f"❌ 查询设备信息异常：{str(e)}")
            return None

    def get_all_data(self):
        """获取所有设备数据"""
        print("获取所有设备数据...")

        # 获取Token
        token = self.get_token()
        if not token:
            return {"error": "无法获取Token"}

        result = {
            "device_info": None,
            "shadow_data": None,
            "timestamp": datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        }

        # 查询设备信息
        device_info = self.query_device_info()
        if device_info:
            result["device_info"] = device_info

        # 查询设备影子
        shadow_data = self.query_device_shadow()
        if shadow_data:
            result["shadow_data"] = shadow_data

        return result


# 创建Flask应用
app = Flask(__name__)
iot_client = HuaweiCloudIoT()

# HTML模板 - 现代化设计
HTML_TEMPLATE = '''
<!DOCTYPE html>
<html lang="zh-CN">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
    <title>水质检测系统</title>
    <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.4.0/css/all.min.css">
    <style>
        :root {
            --primary: #2c7be5;
            --secondary: #00d97e;
            --danger: #e63757;
            --warning: #f6c343;
            --dark: #283e59;
            --light: #f9fafd;
            --gray: #95aac9;
        }

        * {
            margin: 0;
            padding: 0;
            box-sizing: border-box;
            -webkit-tap-highlight-color: transparent;
        }

        body {
            font-family: 'Segoe UI', 'PingFang SC', 'Microsoft YaHei', sans-serif;
            background: linear-gradient(135deg, #1e3c72 0%, #2a5298 100%);
            color: #333;
            min-height: 100vh;
            padding: 0;
            overflow-x: hidden;
        }

        .container {
            max-width: 100%;
            padding: 20px 15px;
            margin: 0 auto;
        }

        .header {
            text-align: center;
            color: white;
            margin-bottom: 25px;
            padding: 20px 0;
        }

        .header h1 {
            font-size: 1.8rem;
            margin-bottom: 8px;
            font-weight: 600;
            text-shadow: 0 2px 4px rgba(0,0,0,0.2);
        }

        .header p {
            font-size: 0.95rem;
            opacity: 0.85;
            font-weight: 300;
        }

        .status-bar {
            display: flex;
            justify-content: space-between;
            align-items: center;
            background: rgba(255,255,255,0.1);
            backdrop-filter: blur(10px);
            border-radius: 15px;
            padding: 12px 20px;
            margin-bottom: 20px;
            color: white;
            font-size: 0.9rem;
        }

        .status-indicator {
            display: flex;
            align-items: center;
            gap: 8px;
        }

        .status-dot {
            width: 10px;
            height: 10px;
            border-radius: 50%;
            background: var(--secondary);
            animation: pulse 2s infinite;
        }

        @keyframes pulse {
            0% { opacity: 1; }
            50% { opacity: 0.5; }
            100% { opacity: 1; }
        }

        .dashboard {
            display: grid;
            grid-template-columns: 1fr;
            gap: 18px;
            margin-bottom: 25px;
        }

        .card {
            background: white;
            border-radius: 20px;
            padding: 22px;
            box-shadow: 0 10px 30px rgba(0,0,0,0.15);
            transition: transform 0.3s ease, box-shadow 0.3s ease;
        }

        .card:hover {
            transform: translateY(-5px);
            box-shadow: 0 15px 35px rgba(0,0,0,0.2);
        }

        .card-header {
            display: flex;
            justify-content: space-between;
            align-items: center;
            margin-bottom: 20px;
        }

        .card-title {
            font-size: 1.2rem;
            font-weight: 600;
            color: var(--dark);
            display: flex;
            align-items: center;
            gap: 10px;
        }

        .card-title i {
            color: var(--primary);
            font-size: 1.3rem;
        }

        .sensor-grid {
            display: grid;
            grid-template-columns: repeat(2, 1fr);
            gap: 15px;
        }

        .sensor-card {
            background: linear-gradient(135deg, #f0f7ff 0%, #e1effe 100%);
            border-radius: 15px;
            padding: 18px;
            text-align: center;
            border-left: 4px solid var(--primary);
        }

        .sensor-card.warning {
            background: linear-gradient(135deg, #fff5f0 0%, #feece1 100%);
            border-left-color: var(--warning);
        }

        .sensor-card.danger {
            background: linear-gradient(135deg, #fff0f0 0%, #fee1e1 100%);
            border-left-color: var(--danger);
        }

        .sensor-icon {
            font-size: 1.8rem;
            margin-bottom: 10px;
            color: var(--primary);
        }

        .sensor-card.warning .sensor-icon {
            color: var(--warning);
        }

        .sensor-card.danger .sensor-icon {
            color: var(--danger);
        }

        .sensor-name {
            font-size: 0.85rem;
            color: var(--gray);
            margin-bottom: 8px;
            font-weight: 500;
        }

        .sensor-value {
            font-size: 1.5rem;
            font-weight: 700;
            color: var(--dark);
            margin-bottom: 5px;
        }

        .sensor-unit {
            font-size: 0.8rem;
            color: var(--gray);
        }

        .info-grid {
            display: grid;
            grid-template-columns: repeat(2, 1fr);
            gap: 15px;
        }

        .info-item {
            display: flex;
            flex-direction: column;
        }

        .info-label {
            font-size: 0.85rem;
            color: var(--gray);
            margin-bottom: 5px;
            font-weight: 500;
        }

        .info-value {
            font-size: 1.1rem;
            font-weight: 600;
            color: var(--dark);
        }

        .refresh-info {
            text-align: center;
            color: rgba(255,255,255,0.7);
            font-size: 0.85rem;
            margin-top: 15px;
        }

        .last-update {
            text-align: center;
            color: rgba(255,255,255,0.6);
            font-size: 0.8rem;
            margin-top: 5px;
        }

        /* 响应式调整 */
        @media (min-width: 480px) {
            .container {
                max-width: 450px;
            }

            .sensor-grid {
                grid-template-columns: repeat(2, 1fr);
            }
        }

        @media (min-width: 768px) {
            .container {
                max-width: 700px;
                padding: 30px 20px;
            }

            .dashboard {
                grid-template-columns: 1fr 1fr;
            }

            .sensor-grid {
                grid-template-columns: repeat(2, 1fr);
            }

            .header h1 {
                font-size: 2.2rem;
            }
        }

        /* 加载动画 */
        .loading {
            display: flex;
            justify-content: center;
            align-items: center;
            height: 120px;
            color: var(--gray);
        }

        .spinner {
            width: 40px;
            height: 40px;
            border: 4px solid rgba(44, 123, 229, 0.2);
            border-left: 4px solid var(--primary);
            border-radius: 50%;
            animation: spin 1s linear infinite;
        }

        @keyframes spin {
            0% { transform: rotate(0deg); }
            100% { transform: rotate(360deg); }
        }
    </style>
</head>
<body>
    <div class="container">
        <div class="header">
            <h1><i class="fas fa-water"></i> 水质检测系统</h1>
            <p>实时监测水质数据</p>
        </div>

        <div class="status-bar">
            <div class="status-indicator">
                <div class="status-dot"></div>
                <span>实时监控中</span>
            </div>
            <div id="connectionStatus">
                <i class="fas fa-cloud"></i> 华为云 IoT
            </div>
        </div>

        <div class="dashboard">
            <div class="card">
                <div class="card-header">
                    <h2 class="card-title"><i class="fas fa-tachometer-alt"></i> 环境指标</h2>
                </div>
                <div id="sensorData" class="sensor-grid">
                    <div class="loading">
                        <div class="spinner"></div>
                    </div>
                </div>
            </div>

            <div class="card">
                <div class="card-header">
                    <h2 class="card-title"><i class="fas fa-info-circle"></i> 设备信息</h2>
                </div>
                <div id="deviceInfo" class="info-grid">
                    <div class="loading">
                        <div class="spinner"></div>
                    </div>
                </div>
            </div>
        </div>

        <div class="refresh-info">
            <i class="fas fa-sync-alt"></i> 数据每3秒自动更新
        </div>

        <div class="last-update" id="timestamp">
            最后更新: 加载中...
        </div>
    </div>

    <script>
        // 获取传感器数据并更新UI
        async function updateSensorData() {
            try {
                const response = await fetch('/api/data');
                const data = await response.json();

                // 更新传感器数据
                if (data.shadow_data && data.shadow_data.shadow) {
                    const shadow = data.shadow_data.shadow;
                    let sensorHtml = '';

                    shadow.forEach(service => {
                        if (service.service_id === '11111' && service.reported && service.reported.properties) {
                            const props = service.reported.properties;

                            // 温度卡片
                            let tempClass = '';
                            let tempIcon = 'fas fa-thermometer-half';
                            if (props.current_temperature > 28) {
                                tempClass = 'warning';
                                tempIcon = 'fas fa-temperature-high';
                            }

                            sensorHtml += `
                                <div class="sensor-card ${tempClass}">
                                    <div class="sensor-icon">
                                        <i class="${tempIcon}"></i>
                                    </div>
                                    <div class="sensor-name">温度</div>
                                    <div class="sensor-value">${props.current_temperature || '--'}</div>
                                    <div class="sensor-unit">°C</div>
                                </div>
                            `;

                            // pH值卡片
                            let phClass = '';
                            let phIcon = 'fas fa-vial';
                            if (props.current_ph < 6.5 || props.current_ph > 8.5) {
                                phClass = 'danger';
                                phIcon = 'fas fa-exclamation-triangle';
                            }

                            sensorHtml += `
                                <div class="sensor-card ${phClass}">
                                    <div class="sensor-icon">
                                        <i class="${phIcon}"></i>
                                    </div>
                                    <div class="sensor-name">pH值</div>
                                    <div class="sensor-value">${props.current_ph || '--'}</div>
                                    <div class="sensor-unit">pH</div>
                                </div>
                            `;

                            // 浊度卡片
                            let turbidityClass = '';
                            let turbidityIcon = 'fas fa-tint';
                            if (props.current_turbidity > 50) {
                                turbidityClass = 'warning';
                                turbidityIcon = 'fas fa-tint-slash';
                            }

                            sensorHtml += `
                                <div class="sensor-card ${turbidityClass}">
                                    <div class="sensor-icon">
                                        <i class="${turbidityIcon}"></i>
                                    </div>
                                    <div class="sensor-name">浊度</div>
                                    <div class="sensor-value">${props.current_turbidity || '--'}</div>
                                    <div class="sensor-unit">NTU</div>
                                </div>
                            `;

                            // 设备状态卡片
                            sensorHtml += `
                                <div class="sensor-card">
                                    <div class="sensor-icon">
                                        <i class="fas fa-check-circle"></i>
                                    </div>
                                    <div class="sensor-name">设备状态</div>
                                    <div class="sensor-value">正常</div>
                                    <div class="sensor-unit">在线</div>
                                </div>
                            `;
                        }
                    });

                    document.getElementById('sensorData').innerHTML = sensorHtml || '<div class="sensor-card"><div class="sensor-name">暂无数据</div></div>';
                }

                // 更新设备信息
                if (data.device_info) {
                    const device = data.device_info;
                    const deviceHtml = `
                        <div class="info-item">
                            <div class="info-label">设备ID</div>
                            <div class="info-value">${device.device_id || '--'}</div>
                        </div>
                        <div class="info-item">
                            <div class="info-label">设备状态</div>
                            <div class="info-value">${device.status === 'ACTIVE' ? '在线' : '离线'}</div>
                        </div>
                        <div class="info-item">
                            <div class="info-label">最后通信</div>
                            <div class="info-value">${device.connection_info ? (device.connection_info.last_updated_time || '--') : '--'}</div>
                        </div>
                        <div class="info-item">
                            <div class="info-label">创建时间</div>
                            <div class="info-value">${device.create_time || '--'}</div>
                        </div>
                    `;

                    document.getElementById('deviceInfo').innerHTML = deviceHtml;
                }

                // 更新时间戳
                document.getElementById('timestamp').textContent = `最后更新: ${data.timestamp}`;

            } catch (error) {
                console.error('数据更新失败:', error);
                document.getElementById('sensorData').innerHTML = `
                    <div class="sensor-card danger">
                        <div class="sensor-icon">
                            <i class="fas fa-exclamation-triangle"></i>
                        </div>
                        <div class="sensor-name">连接错误</div>
                        <div class="sensor-value">--</div>
                        <div class="sensor-unit">请检查网络</div>
                    </div>
                `;
            }
        }

        // 页面加载时立即获取数据
        document.addEventListener('DOMContentLoaded', function() {
            updateSensorData();

            // 每3秒自动更新数据
            setInterval(updateSensorData, 3000);
        });
    </script>
</body>
</html>
'''


@app.route('/')
def index():
    """主页面"""
    return render_template_string(HTML_TEMPLATE)


@app.route('/api/data')
def api_data():
    """API接口，返回设备数据"""
    data = iot_client.get_all_data()
    return jsonify(data)


def get_local_ip():
    """获取本地IP地址"""
    try:
        # 创建一个临时socket来获取本地IP
        import socket
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.connect(("8.8.8.8", 80))
        ip = s.getsockname()[0]
        s.close()
        return ip
    except:
        return "127.0.0.1"


def run_flask_app():
    """运行Flask应用"""
    local_ip = get_local_ip()
    print(f"\n🌐 水质检测系统系统已启动!")
    print(f"📍 本地访问: http://localhost:5001")
    print(f"📱 手机访问: http://{local_ip}:5001")
    print(f"🔄 数据每3秒自动刷新")
    print(f"⏹️  按 Ctrl+C 停止服务\n")

    # 在浏览器中打开页面
    webbrowser.open('http://localhost:5001')

    app.run(host='0.0.0.0', port=5001, debug=False)


def main():
    """主函数"""
    print("水质检测系统系统")
    print("=" * 50)

    # 测试连接
    iot_client = HuaweiCloudIoT()
    print("正在测试华为云连接...")

    token = iot_client.get_token()
    if not token:
        print("❌ 无法连接到华为云，请检查配置")
        return

    print("✅ 华为云连接成功")

    # 启动Web界面
    run_flask_app()


if __name__ == "__main__":
    main()