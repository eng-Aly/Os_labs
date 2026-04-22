#  Docker Desktop Installation Guide (Ubuntu)

## 1. Install GNOME Terminal (if not installed)
```bash
sudo apt install gnome-terminal
```

---

## 2. Initialize Source Repositories

### Add Docker's official GPG key:
```bash
sudo apt update
sudo apt install ca-certificates curl

sudo install -m 0755 -d /etc/apt/keyrings

sudo curl -fsSL https://download.docker.com/linux/ubuntu/gpg \
  -o /etc/apt/keyrings/docker.asc

sudo chmod a+r /etc/apt/keyrings/docker.asc
```

---

### Add Docker repository to APT sources:
```bash
sudo tee /etc/apt/sources.list.d/docker.sources <<EOF
Types: deb
URIs: https://download.docker.com/linux/ubuntu
Suites: $(. /etc/os-release && echo "${UBUNTU_CODENAME:-$VERSION_CODENAME}")
Components: stable
Architectures: $(dpkg --print-architecture)
Signed-By: /etc/apt/keyrings/docker.asc
EOF
```

---

## 3. Download Docker Desktop

Download from:
https://desktop.docker.com/linux/main/amd64/docker-desktop-amd64.deb

Place the file in your `~/Downloads` directory.

---

## 4. Install Docker Desktop

```bash
sudo apt-get update
sudo apt install ~/Downloads/docker-desktop-amd64.deb
```

### Possible Warning (Safe to Ignore)
N: Download is performed unsandboxed as root...

### Optional Fix for Warning
```bash
chmod o+r ~/Downloads/docker-desktop-amd64.deb
```

---

##  Docker Installed!

---

## 5. (Optional) Docker Login Setup

### Install required tools:
```bash
sudo apt install pass gnupg2
```

---

### Generate a GPG key:
```bash
gpg --full-generate-key
```

Choose:
- RSA & RSA  
- 3072 or 4096 bits  
- Your name/email  

---

### List keys:
```bash
gpg --list-keys
```

Copy the **long hexadecimal key ID**.

---

### Initialize password store:
```bash
pass init YOUR_KEY_ID
```

---

### Login to Docker:
```bash
docker login
```

- Copy the one-time code  
- Paste it in the browser link  

---

##  Done!
