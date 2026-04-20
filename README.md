# P2P Chat Project

Bu proje, BIL314 Bilgisayar Aglari dersi kapsaminda gelistirilmis bir sohbet uygulamasidir. Sistem, TCP tabanli iletisim ve paket tabanli bir protokol kullanarak istemciler arasinda mesajlasma saglar.

## Icerik

- `server/`: Kimlik dogrulama, oturum yonetimi ve paket yonlendirme yapan sunucu
- `client/`: Qt tabanli istemci uygulamasi (giris, peer secimi, sohbet ekrani)
- `Proje Raporu.docx`: Proje dokumani

## Ozellikler

- Kayit ve giris (username/password)
- Oturum icin `peerId` ve `token` uretimi
- Peer'e baglanti istegi gonderme (`PKT_CONNECT_REQ`)
- Anlik metin mesaji gonderme/alma (`PKT_MSG_SEND`, `PKT_MSG_RECV`)
- Fotograf gonderme/alma (`PKT_PHOTO_SEND`, `PKT_PHOTO_RECV`)
- Paket basligi ile tip + uzunluk tabanli protokol (`PacketHeader`)

## Teknik Yapi

Iletisim, `protocol.h` icindeki ortak paket fonksiyonlari ile yapilir:

- `sendAll` / `recvAll`: Veri parcalarini tamamini gonderip alma
- `sendPacket` / `recvPacket`: Header + payload iletimi
- `packFields` / `unpackFields`: Null-terminated alan paketleme/parcalama

Sunucu varsayilan olarak `54321` portunda calisir.

## Gereksinimler

- Windows 10/11
- CMake 3.12+ (server icin)
- C++17 uyumlu derleyici (MinGW/MSVC)
- Qt 5/6 (qmake) (client icin)
- Winsock2 (`ws2_32`)

## Derleme

### Server (CMake)

```powershell
cd server
cmake -S . -B build
cmake --build build --config Release
```

### Client (qmake)

Qt Creator ile `client/client.pro` dosyasini acip derleyebilirsiniz.

Alternatif komut satiri:

```powershell
cd client
qmake client.pro
mingw32-make
```

## Calistirma

1. Once server'i baslatin.
2. Sonra en az iki istemci acin.
3. Istemcilerde kayit/giris yapin.
4. Peer secip baglanti istegi gonderin.
5. Mesaj veya fotograf gonderin.

## Notlar

- Derleme ciktisi klasorleri (`build/`) repoya eklenmemelidir.
- Bu repo icinde bunun icin `.gitignore` dosyasi bulunur.
- `server/users.dat` dosyasi sunucu tarafi kullanici verisi icin olusturulabilir.

## Lisans

Bu proje egitsel amaclidir.
