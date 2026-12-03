#ifndef FTPCLIENT_H_INCLUDED
#define FTPCLIENT_H_INCLUDED

#include "tcpclient.h"
#include "ftptypes.h"


class FTPClient : public TcpClient
{
private:
    string         host;            
    SessionState   state;
    TcpSocket      dataSocket;      
    bool           dataConnected;
    string         dataHost;       
    unsigned short dataPort;

public:
    FTPClient();
    ~FTPClient();

    
    FTPReply executeCommand(const string cmd_argv[], int cmd_argc);

    
    FTPReply openConnection(const string& hostname, unsigned short port);        
    FTPReply login(const string& user, const string& pass);                      
    FTPReply changeDirectory(const string& pathname);                            
    FTPReply makeDirectory(const string& pathname);                             
    FTPReply enterPassiveMode();                                                 
    FTPReply listDirectory();                                                    
    FTPReply uploadFile(const string& localPath, const string& remoteName);      
    FTPReply deleteFile(const string& filename);                                 
    FTPReply quitSession();                                                      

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
