#!/usr/bin/env bash
# DeskBot server install for an Oracle Cloud (Oracle Linux 9, ARM) VM.
#   From the Mac (desk/ folder):
#     rsync -a -e "ssh -i ~/.ssh/your-key" --exclude .venv --exclude '*.wav' server/ USER@SERVER:~/deskbot/
#     ssh -i ~/.ssh/your-key USER@SERVER 'bash ~/deskbot/deploy/install.sh'
# Result: Caddy on 80/443 (Let's Encrypt certificate for <ip-with-dashes>.sslip.io)
#         -> server.py on 127.0.0.1:8765, protected by a random DESKBOT_TOKEN.
set -euo pipefail
# SELinux (Oracle Linux) does not let services run programs from /home: install under /opt.
APP=/opt/deskbot
sudo mkdir -p $APP && sudo chown "$USER:$USER" $APP
rsync -a --exclude .venv --exclude .env "$HOME/deskbot/" $APP/
cd $APP

IP=$(curl -s https://api.ipify.org)
HOST="${DESKBOT_HOST:-${IP//./-}.sslip.io}"
echo ">> public address: https://$HOST"

# ---- python env -------------------------------------------------------------
sudo dnf install -y -q gcc gcc-c++ tar >/dev/null
command -v uv >/dev/null || curl -LsSf https://astral.sh/uv/install.sh | sh
export PATH="$HOME/.local/bin:$PATH"
UV_PYTHON_INSTALL_DIR=$APP/python uv venv -q --allow-existing --python 3.12 .venv
uv pip install -q --python .venv/bin/python -r requirements.txt

# ---- settings (.env, only readable by this user) ----------------------------
ENVF=/etc/deskbot.env      # root-only; systemd reads it
if ! sudo test -f $ENVF; then
  TOKEN=$(openssl rand -hex 12)
  sudo tee $ENVF >/dev/null <<EOF
DESKBOT_TOKEN=$TOKEN
DESKBOT_BIND=127.0.0.1
DESKBOT_DISCOVERY=0
DESKBOT_WHISPER=base
DESKBOT_WHISPER_DEVICE=cpu
# Claude key: sudo nano /etc/deskbot.env, add it, remove DESKBOT_DRY_RUN, then: sudo systemctl restart deskbot
# ANTHROPIC_API_KEY=your-key-here
# DESKBOT_REQUIRE_ROBOT_KEY=1   # robots bring their own key (settings page), the server has none
DESKBOT_DRY_RUN=1
EOF
  sudo chmod 600 $ENVF
fi
sudo restorecon -R $APP 2>/dev/null || true

# ---- deskbot service --------------------------------------------------------
sudo tee /etc/systemd/system/deskbot.service >/dev/null <<EOF
[Unit]
Description=DeskBot server
After=network-online.target
[Service]
User=$USER
WorkingDirectory=$APP
EnvironmentFile=$ENVF
ExecStart=$APP/.venv/bin/python server.py
Restart=always
RestartSec=3
[Install]
WantedBy=multi-user.target
EOF

# ---- Caddy (TLS + websocket proxy) ------------------------------------------
if ! command -v caddy >/dev/null; then
  curl -sL "https://caddyserver.com/api/download?os=linux&arch=arm64" -o /tmp/caddy
  sudo install -m 755 /tmp/caddy /usr/local/bin/caddy
  sudo restorecon /usr/local/bin/caddy 2>/dev/null || true
  id caddy >/dev/null 2>&1 || sudo useradd --system --home /var/lib/caddy --create-home --shell /sbin/nologin caddy
fi
sudo mkdir -p /etc/caddy
sudo tee /etc/caddy/Caddyfile >/dev/null <<EOF
$HOST {
    reverse_proxy 127.0.0.1:8765
}
EOF
sudo tee /etc/systemd/system/caddy.service >/dev/null <<'EOF'
[Unit]
Description=Caddy
After=network-online.target
[Service]
User=caddy
Group=caddy
ExecStart=/usr/local/bin/caddy run --environ --config /etc/caddy/Caddyfile
ExecReload=/usr/local/bin/caddy reload --config /etc/caddy/Caddyfile
AmbientCapabilities=CAP_NET_BIND_SERVICE
Restart=on-failure
[Install]
WantedBy=multi-user.target
EOF

# ---- firewall (80/443 only; 8765 stays private) -----------------------------
sudo firewall-cmd -q --permanent --add-service=http --add-service=https
sudo firewall-cmd -q --reload

sudo systemctl daemon-reload
sudo systemctl enable --now deskbot caddy
sudo systemctl restart deskbot caddy
echo ">> done. Robot setup page: server = $HOST, port = 443, token = $(sudo grep DESKBOT_TOKEN $ENVF | cut -d= -f2)"
