# P2P Chat (Qt Client + C++ Server)

Bu proje, Windows ortaminda calisan basit bir P2P sohbet uygulamasidir.

- `client`: Qt Widgets tabanli masaustu istemci (`qmake` projesi)
- `server`: WinSock tabanli C++ sunucu (`CMake` projesi)

## Ozellikler

- Kullanici kaydi ve giris
- Peer ID ile baglanti isteme
- Metin mesaji gonderme/alma
- Fotograf gonderme/alma (sunucu tarafinda 10 MB limit)

## Gereksinimler

- Windows 10/11
- Qt 6 (MinGW kit ile)
- MinGW (Qt Tools icindeki `mingw1310_64` yeterli)
- CMake (Qt Tools icindeki CMake yeterli)

Ornek kurulu yollar:

- `C:/Qt/6.11.0/mingw_64/bin`
- `C:/Qt/Tools/mingw1310_64/bin`
- `C:/Qt/Tools/CMake_64/bin`

## Derleme

### 1) Server (CMake + MinGW)

```powershell
cd server
cmake -S . -B build -G "MinGW Makefiles" `
  -DCMAKE_CXX_COMPILER="C:/Qt/Tools/mingw1310_64/bin/g++.exe"
cmake --build build -j 4
```

Olusan cikti:

- `server/build/server.exe`

### 2) Client (qmake + mingw32-make)

```powershell
cd client
mkdir build -ErrorAction SilentlyContinue
cd build
C:/Qt/6.11.0/mingw_64/bin/qmake.exe ../client.pro
C:/Qt/Tools/mingw1310_64/bin/mingw32-make.exe -j4
```

Olusan cikti:

- `client/build/p2pchat.exe`

## Calistirma

1. Once `server/build/server.exe` calistirin.
2. Sonra `client/build/p2pchat.exe` acin.
3. Istemci baglanti ekraninda sunucu IP/port bilgilerini girin.

## Notlar

- MinGW ile derlenen exe dosyalari, calisma zamaninda bazi DLL dosyalarina ihtiyac duyar.
- Client icin gerekli Qt DLL/plugin kopyalamasi:

```powershell
C:/Qt/6.11.0/mingw_64/bin/windeployqt.exe --release client/build/p2pchat.exe
```

- Server icin en az su DLL'ler `server.exe` ile ayni klasorde olmali:
  - `libgcc_s_seh-1.dll`
  - `libstdc++-6.dll`
  - `libwinpthread-1.dll`
