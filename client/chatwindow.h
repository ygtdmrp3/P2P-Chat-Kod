#pragma once

#include <QMainWindow>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QString>
#include <QByteArray>

class QLabel;
class QLineEdit;
class QPushButton;
class QScrollArea;
class SocketClient;

class ChatWindow : public QMainWindow {
    Q_OBJECT

public:
    ChatWindow(SocketClient* client, const QString& myUsername,
               const QString& myPeerId, const QString& token,
               const QString& targetPeerId, const QString& targetUsername = "",
               QWidget* parent = nullptr);
    ~ChatWindow() override;

    // Called by PeerLobbyWindow to inject buffered messages
    void addPendingMessage(const QString& senderPeerId, const QString& text);
    void addPendingPhoto(const QString& senderPeerId, const QString& filename,
                         const QByteArray& data);

protected:
    void closeEvent(QCloseEvent* e) override;

private slots:
    void onSendClicked();
    void onPhotoClicked();
    void onMessageReceived(QString senderPeerId, QString message);
    void onPhotoReceived(QString senderPeerId, QString filename, QByteArray data);
    void onServerInfo(QString message);
    void onConnectionLost();
    void onConnectAcked(QString peerId, QString username);

private:
    void addTextBubble(const QString& text, bool fromMe,
                       const QString& senderLabel = "");
    void addImageBubble(const QByteArray& data, const QString& filename,
                        bool fromMe, const QString& senderLabel = "");
    void addSystemLine(const QString& text);
    void scrollToBottom();
    void ensureReceivedDir();

    SocketClient* m_client;
    QString       m_myUsername;
    QString       m_myPeerId;
    QString       m_token;
    QString       m_targetPeerId;
    QString       m_receivedDir;
    int           m_photoCounter = 0;

    QScrollArea*  m_scrollArea;
    QWidget*      m_chatContainer;
    QVBoxLayout*  m_chatLayout;
    QLineEdit*    m_msgInput;
    QPushButton*  m_sendBtn;
    QLabel*       m_headerName;
};
