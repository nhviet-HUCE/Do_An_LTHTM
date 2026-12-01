#include "ftpclient.h"

#include <cstdlib>
#include <cctype>
#include <fstream>
#include <sstream>

static const unsigned short DEFAULT_FTP_PORT = 21;

// Cu phap cua tung lenh (dung khi bao loi cu phap)
static string usageOf(const string& name)
{
    if (name == "OPEN")  return "OPEN hostname [port]";
    if (name == "USER") return  "USER username";
    if (name == "PASS") return  "PASS password";
    if (name == "CWD")   return "CWD pathname";
    if (name == "MKD")   return "MKD pathname";
    if (name == "DELE")  return "DELE filename";
    if (name == "STOR")  return "STOR localfile [remotename]";
    return name;
}

FTPClient::FTPClient()
    : state(DISCONNECTED), dataConnected(false), dataPort(0)
{
}

FTPClient::~FTPClient()
{
    // Du phong: neu chuong trinh thoat ma chua QUIT thi bao server truoc khi dong
    if (isConnected())
    {
        sendStringRequest("QUIT\r\n");
    }
    closeAll();
}

/* ====================== Cong vao tu FTPCLI ====================== */

FTPReply FTPClient::executeCommand(const string cmd_argv[], int cmd_argc)
{
    FTPCommand cmd = parseCommand(cmd_argv, cmd_argc);

    if (cmd.name.empty())
    {
        return FTPReply(500, "Empty command.");
    }
    if (!cmd.isKnown())
    {
        return FTPReply(500, "Unknown command: " + cmd.name + ". Type 'help' to see usage.");
    }
    if (!cmd.isValidSyntax())
    {
        return FTPReply(501, "Syntax error. Usage: " + usageOf(cmd.name));
    }

    if (cmd.name == "OPEN")
    {
        unsigned short port = DEFAULT_FTP_PORT;
        if (cmd.args.size() == 2)
        {
            int p = atoi(cmd.args[1].c_str());
            if (p <= 0 || p > 65535)
            {
                return FTPReply(501, "Syntax error. Invalid port: " + cmd.args[1]);
            }
            port = (unsigned short)p;
        }
        return openConnection(cmd.args[0], port);
    }
    if (cmd.name == "USER") return sendUser(cmd.args[0]);
    if (cmd.name == "PASS") return sendPass(cmd.args[0]);
    if (cmd.name == "CWD")   return changeDirectory(cmd.args[0]);
    if (cmd.name == "MKD")   return makeDirectory(cmd.args[0]);
    if (cmd.name == "PASV")  return enterPassiveMode();
    if (cmd.name == "LIST")  return listDirectory();
    if (cmd.name == "DELE")  return deleteFile(cmd.args[0]);
    if (cmd.name == "QUIT")  return quitSession();
    if (cmd.name == "STOR")
    {
        string local  = cmd.args[0];
        string remote;
        if (cmd.args.size() == 2)
        {
            remote = cmd.args[1];
        }
        else
        {
            size_t pos = local.find_last_of("/\\");   // lay ten file tu duong dan
            remote = (pos == string::npos) ? local : local.substr(pos + 1);
        }
        return uploadFile(local, remote);
    }
    return FTPReply(500, "Unknown command: " + cmd.name);
}

/* ====================== Usecase ====================== */

// UC09 - Mo ket noi
FTPReply FTPClient::openConnection(const string& hostname, unsigned short port)
{
    if (isConnected())
    {
        return FTPReply(503, "Already connected. Use QUIT first.");
    }

    if (!open(hostname, port))               // TcpClient::open
    {
        localsocket.close();                 // lan sau open se tao socket moi
        ostringstream oss;
        oss << "Failed to connect to " << hostname << ":" << port;
        return FTPReply(421, oss.str());
    }
    host = hostname;

    FTPReply reply = readReply();            // 220 chao mung
    if (reply.code != 220)
    {
        closeAll();
        return reply;
    }
    state = CONNECTED;
    return reply;
}

// UC05 - Dang nhap
FTPReply FTPClient::sendUser(const string& user)
{
    if (state == DISCONNECTED) return FTPReply(503, "Not connected. Use OPEN first.");
    if (state == LOGGED_IN)    return FTPReply(503, "Already logged in.");

    FTPReply reply = transact("USER", user);
    if (reply.code == 230 && state != DISCONNECTED)
    {
        // Một số server cho phép vào thẳng không cần PASS
        state = LOGGED_IN;
    }
    return reply;
}

FTPReply FTPClient::sendPass(const string& pass)
{
    if (state == DISCONNECTED) return FTPReply(503, "Not connected. Use OPEN first.");
    if (state == LOGGED_IN)    return FTPReply(503, "Already logged in.");

    FTPReply reply = transact("PASS", pass);
    if (reply.code == 230 && state != DISCONNECTED)
    {
        state = LOGGED_IN;
    }
    return reply;
}

// UC06 - Chuyen thu muc lam viec
FTPReply FTPClient::changeDirectory(const string& pathname)
{
    if (state != LOGGED_IN) return notLoggedInReply();
    return transact("CWD", pathname);
}

// UC07 - Tao thu muc moi
FTPReply FTPClient::makeDirectory(const string& pathname)
{
    if (state != LOGGED_IN) return notLoggedInReply();
    return transact("MKD", pathname);
}

// UC01 - Khoi tao Passive Mode
FTPReply FTPClient::enterPassiveMode()
{
    if (state != LOGGED_IN) return notLoggedInReply();

    closeDataSocket();                       // moi lan truyen can mot data connection moi

    FTPReply reply = transact("PASV");
    if (reply.code != 227)
    {
        return reply;                        // loi tu server (500/501/502/421/530...)
    }
    if (!parsePassiveReply(reply))
    {
        return FTPReply(501, "Cannot parse passive address from server reply: " + reply.message);
    }

    ostringstream addr;
    addr << dataHost << ":" << dataPort;

    try
    {
        dataSocket.connect(dataHost, dataPort);
        dataConnected = true;
    }
    catch (SocketException& e)
    {
        closeDataSocket();
        return FTPReply(425, "Cannot open data connection to " + addr.str() + " (" + e.what() + ")");
    }
    return FTPReply(227, "Entering Passive Mode. Data connection established to " + addr.str());
}

// UC02 - Xem noi dung thu muc hien tai
FTPReply FTPClient::listDirectory()
{
    if (state != LOGGED_IN) return notLoggedInReply();

    FTPReply r = ensureDataConnection();
    if (!r.isSuccess()) return r;

    r = transact("LIST");
    if (r.code != 125 && r.code != 150)
    {
        closeDataSocket();
        return r;                            // vd: 450, 550 bi tu choi; 425 khong mo duoc data connection
    }

    // Doc toan bo du lieu cho den khi server dong data connection
    string listing;
    char   buf[2048];
    bool   failed = false;
    try
    {
        int n;
        while ((n = dataSocket.recv(buf, sizeof(buf))) > 0)
        {
            for (int i = 0; i < n; i++)
            {
                if (buf[i] != '\r') listing += buf[i];   // bo '\r' de in ra khong bi xuong dong thua
            }
        }
    }
    catch (SocketException&)
    {
        failed = true;
    }
    closeDataSocket();

    FTPReply done = readReply();             // 226 Closing data connection
    if (failed)
    {
        return FTPReply(426, "Connection closed, transfer aborted. (" + done.message + ")", listing);
    }
    done.data = listing;
    return done;
}

// UC03 - Dang tai tep tin
FTPReply FTPClient::uploadFile(const string& localPath, const string& remoteName)
{
    if (state != LOGGED_IN) return notLoggedInReply();

    ifstream file(localPath.c_str(), ios::in | ios::binary);
    if (!file.is_open())
    {
        return FTPReply(550, "Cannot open source file: " + localPath);
    }

    FTPReply r = ensureDataConnection();
    if (!r.isSuccess()) return r;

    r = transact("TYPE", "I");              // truyen nhi phan
    if (!r.isSuccess())
    {
        closeDataSocket();
        return r;
    }

    r = transact("STOR", remoteName);
    if (r.code != 125 && r.code != 150)
    {
        closeDataSocket();
        return r;                            // vd: 550 khong co quyen, 532 can tai khoan, 452 het dung luong
    }

    bool failed = false;
    char buf[4096];
    try
    {
        while (file.good() && !failed)
        {
            file.read(buf, sizeof(buf));
            int n = (int)file.gcount();
            int sent = 0;
            while (sent < n)
            {
                int s = dataSocket.send(buf + sent, n - sent);
                if (s <= 0) { failed = true; break; }
                sent += s;
            }
        }
    }
    catch (SocketException&)
    {
        failed = true;
    }
    closeDataSocket();                       // dong data connection = bao het file

    FTPReply done = readReply();             // 226 Closing data connection (hoac 4xx/5xx)
    if (failed)
    {
        return FTPReply(426, "Connection closed, transfer aborted. (" + done.message + ")");
    }
    return done;
}

// UC04 - Xoa tep tin
FTPReply FTPClient::deleteFile(const string& filename)
{
    if (state != LOGGED_IN) return notLoggedInReply();
    return transact("DELE", filename);
}

// UC08 - Ket thuc phien
FTPReply FTPClient::quitSession()
{
    if (!isConnected())
    {
        return FTPReply(221, "No active connection. Goodbye.");
    }
    FTPReply reply = transact("QUIT");
    bool lost = (reply.code == 421);         // mat ket noi luc dang quit
    closeAll();                              // dong socket cuc bo
    if (lost)
    {
        return FTPReply(221, "Connection closed. Goodbye.");
    }
    if (reply.code == 221)
    {
        reply.message += " (connection closed)";
    }
    return reply;
}

/* ====================== Ham noi bo ====================== */

// Tach lenh: name viet HOA, args bo qua phan tu rong
FTPCommand FTPClient::parseCommand(const string cmd_argv[], int cmd_argc)
{
    FTPCommand cmd;
    for (int i = 0; i < cmd_argc; i++)
    {
        if (cmd_argv[i].empty()) continue;
        if (cmd.name.empty())
        {
            string name = cmd_argv[i];
            for (size_t k = 0; k < name.size(); k++)
            {
                name[k] = (char)toupper((unsigned char)name[k]);
            }
            cmd.name = name;
        }
        else
        {
            cmd.args.push_back(cmd_argv[i]);
        }
    }
    return cmd;
}

// Dinh dang lenh gui len server: "VERB arg\r\n"
string FTPClient::buildRequest(const string& verb, const string& arg)
{
    string req = verb;
    if (!arg.empty())
    {
        req += " " + arg;
    }
    return req + "\r\n";
}

// Gui 1 lenh qua control connection va doc phan hoi
FTPReply FTPClient::transact(const string& verb, const string& arg)
{
    if (!isConnected())
    {
        return FTPReply(503, "Not connected. Use OPEN first.");
    }
    if (sendStringRequest(buildRequest(verb, arg)) < 0)     // TcpClient::sendStringRequest
    {
        return handleDisconnect("send failed");
    }
    return readReply();
}

// Doc phan hoi tu server. Phan hoi nhieu dong co dang:
//   220-dong dau
//   dong giua
//   220 dong cuoi
FTPReply FTPClient::readReply()
{
    char buf[1024];

    int n = recvGetLine(buf, sizeof(buf));                  // TcpClient::recvGetLine (da bo "\r\n")
    if (n <= 0)
    {
        return handleDisconnect("no response from server");
    }

    string line(buf);
    if (line.size() < 3 || !isdigit((unsigned char)line[0]) ||
        !isdigit((unsigned char)line[1]) || !isdigit((unsigned char)line[2]))
    {
        return FTPReply(500, "Invalid reply from server: " + line);
    }

    string codeStr = line.substr(0, 3);
    int    code    = atoi(codeStr.c_str());
    string message = (line.size() > 4) ? line.substr(4) : "";

    if (line.size() >= 4 && line[3] == '-')
    {
        for (;;)
        {
            n = recvGetLine(buf, sizeof(buf));
            if (n <= 0)
            {
                return handleDisconnect("no response from server");
            }
            line = buf;
            bool isLast = (line == codeStr) ||
                          (line.size() >= 4 && line.compare(0, 3, codeStr) == 0 && line[3] == ' ');
            if (isLast)
            {
                if (line.size() > 4) message += "\n" + line.substr(4);
                break;
            }
            message += "\n" + line;
        }
    }

    if (code == 421)                         // server bao ngung dich vu / mat ket noi
    {
        closeAll();
        message += " (connection closed)";
    }
    return FTPReply(code, message);
}

// "227 Entering Passive Mode (h1,h2,h3,h4,p1,p2)" -> dataHost, dataPort
bool FTPClient::parsePassiveReply(const FTPReply& reply)
{
    const string& msg = reply.message;
    string nums;

    size_t b = msg.find('(');
    size_t e = msg.find(')');
    if (b != string::npos && e != string::npos && e > b)
    {
        nums = msg.substr(b + 1, e - b - 1);
    }
    else
    {
        size_t d = msg.find_first_of("0123456789");        // mot so server khong co ngoac
        if (d == string::npos) return false;
        nums = msg.substr(d);
    }
    for (size_t i = 0; i < nums.size(); i++)
    {
        if (nums[i] == ',') nums[i] = ' ';
    }

    int v[6];
    istringstream iss(nums);
    for (int i = 0; i < 6; i++)
    {
        if (!(iss >> v[i]) || v[i] < 0 || v[i] > 255) return false;
    }

    ostringstream ip;
    ip << v[0] << "." << v[1] << "." << v[2] << "." << v[3];
    dataHost = ip.str();
    if (dataHost == "0.0.0.0")
    {
        dataHost = host;                     // server khong khai bao IP -> dung IP cua control connection
    }
    dataPort = (unsigned short)(v[4] * 256 + v[5]);
    return true;
}

// Neu chua co data connection thi tu thuc hien PASV (UC01 duoc include trong UC02, UC03)
FTPReply FTPClient::ensureDataConnection()
{
    if (dataConnected)
    {
        return FTPReply(200, "Data connection ready.");
    }
    return enterPassiveMode();
}

// Loi khi thao tac can dang nhap nhung chua dang nhap / chua ket noi
FTPReply FTPClient::notLoggedInReply()
{
    if (state == DISCONNECTED)
    {
        return FTPReply(503, "Not connected. Use OPEN first.");
    }
    return FTPReply(530, "Not logged in. Use LOGIN first.");
}

// Mat ket noi dot ngot: dong socket cuc bo, ve trang thai DISCONNECTED
FTPReply FTPClient::handleDisconnect(const string& reason)
{
    closeAll();
    return FTPReply(421, "Connection lost / service unavailable (" + reason + "). Local socket closed.");
}

void FTPClient::closeDataSocket()
{
    dataSocket.close();                      // lan connect sau se tu tao socket moi
    dataConnected = false;
}

void FTPClient::closeAll()
{
    closeDataSocket();
    TcpClient::close();                      // shutdown + close control socket, connected = false
    state = DISCONNECTED;
}
