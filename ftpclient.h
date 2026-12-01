#ifndef FTPCLIENT_H_INCLUDED
#define FTPCLIENT_H_INCLUDED

#include "tcpclient.h"
#include "ftptypes.h"

/*
 * FTPClient: ke thua TcpClient cua thay.
 *  - control connection : localsocket (thua huong tu TcpClient)
 *  - data connection    : dataSocket (TcpSocket, tao sau lenh PASV)
 * Dich lenh tu FTPCLI sang lenh FTP, gui len Server, doc phan hoi va tra ve
 * cho FTPCLI duoi dang FTPReply. Lop nay KHONG in gi ra man hinh.
 */
class FTPClient : public TcpClient
{
private:
    string         host;            // server dang ket noi
    SessionState   state;
    TcpSocket      dataSocket;      // data connection
    bool           dataConnected;
    string         dataHost;        // dia chi data connection (lay tu phan hoi 227)
    unsigned short dataPort;

public:
    FTPClient();
    ~FTPClient();

    // Cong vao duy nhat cho FTPCLI: nhan lenh da tach tu, tra ve ket qua
    FTPReply executeCommand(const string cmd_argv[], int cmd_argc);

    // Cac thao tac theo Usecase
    FTPReply openConnection(const string& hostname, unsigned short port);        // UC09
    FTPReply sendUser(const string& user);                                       // UC05a - USER
    FTPReply sendPass(const string& pass);                                       // UC05b - PASS
    FTPReply changeDirectory(const string& pathname);                            // UC06
    FTPReply makeDirectory(const string& pathname);                              // UC07
    FTPReply enterPassiveMode();                                                 // UC01
    FTPReply listDirectory();                                                    // UC02
    FTPReply uploadFile(const string& localPath, const string& remoteName);      // UC03
    FTPReply deleteFile(const string& filename);                                 // UC04
    FTPReply quitSession();                                                      // UC08

    bool         isLoggedIn() { return state == LOGGED_IN; }
    SessionState getState()   { return state; }

private:
    FTPCommand parseCommand(const string cmd_argv[], int cmd_argc);
    string     buildRequest(const string& verb, const string& arg = "");   // "VERB arg\r\n"
    FTPReply   transact(const string& verb, const string& arg = "");       // gui 1 lenh + doc phan hoi
    FTPReply   readReply();                                                // doc phan hoi (ho tro nhieu dong)
    bool       parsePassiveReply(const FTPReply& reply);                   // 227 -> dataHost, dataPort
    FTPReply   ensureDataConnection();                                     // tu PASV neu chua co data connection
    FTPReply   notLoggedInReply();                                         // loi chua ket noi / chua dang nhap
    FTPReply   handleDisconnect(const string& reason);                     // mat ket noi dot ngot
    void       closeDataSocket();
    void       closeAll();
};

#endif // FTPCLIENT_H_INCLUDED
