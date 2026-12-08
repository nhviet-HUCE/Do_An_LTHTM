#include "ftpclient.h"
#include <cstdlib>
#include <cctype>
#include <fstream>
#include <sstream>
#include <iostream>
using namespace std;

static const unsigned short DEFAULT_FTP_PORT = 21;


static string usageOf(const string& name)
{
    if (name == "OPEN")  return "OPEN hostname [port]";
    if (name == "LOGIN") return "LOGIN username password";
    if (name == "CWD")   return "CWD pathname";
    if (name == "MKD")   return "MKD pathname [pathname ...]";
    if (name == "DELE")  return "DELE filename [filename ...]";
    if (name == "STOR")  return "STOR localfile [localfile ...]";
    return name;
}

static FTPReply summarizeBatch(const string& operation,
                              const vector<string>& targets,
                              const vector<FTPReply>& replies)
{
    size_t succeeded = 0;
    int firstFailureCode = 0;
    ostringstream details;

    for (size_t i = 0; i < replies.size(); ++i)
    {
        const FTPReply& reply = replies[i];
        if (reply.isSuccess())
        {
            ++succeeded;
        }
        else if (firstFailureCode == 0)
        {
            firstFailureCode = reply.code;
        }

        details << targets[i] << ": " << reply.code << " " << reply.message;
        if (!reply.data.empty())
        {
            details << "\n" << reply.data;
        }
        if (i + 1 < replies.size())
        {
            details << "\n";
        }
    }
    ostringstream summary;
    summary << operation << ": " << succeeded << " of " << replies.size()
            << " succeeded.";
    return FTPReply(firstFailureCode == 0 ? 200 : firstFailureCode,
                    summary.str(), details.str());
}

FTPClient::FTPClient()
: state(DISCONNECTED), dataConnected(false), dataPort(0)
{

}

FTPClient::~FTPClient()
{
    
    if (isConnected())
    {
        sendStringRequest("QUIT\r\n");
    }
    closeAll();
}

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
            char* end = NULL;
            long p = strtol(cmd.args[1].c_str(), &end, 10);
            if (end == cmd.args[1].c_str() || *end != '\0' || p <= 0 || p > 65535)
            {
                return FTPReply(501, "Syntax error. Invalid port: " + cmd.args[1]);
            }
            port = (unsigned short)p;
        }
        return openConnection(cmd.args[0], port);
    }
    if (cmd.name == "LOGIN") return login(cmd.args[0], cmd.args[1]);
    if (cmd.name == "CWD")   return changeDirectory(cmd.args[0]);
    if (cmd.name == "PASV")  return enterPassiveMode();
    if (cmd.name == "LIST")  return listDirectory();
    if (cmd.name == "QUIT")  return quitSession();
    if (cmd.name == "MKD" || cmd.name == "DELE")
    {
        vector<string> targets;
        vector<FTPReply> replies;
        for (size_t i = 0; i < cmd.args.size(); ++i)
        {
            targets.push_back(cmd.args[i]);
            replies.push_back(cmd.name == "MKD"
                                  ? makeDirectory(cmd.args[i])
                                  : deleteFile(cmd.args[i]));
        }
        return summarizeBatch(cmd.name, targets, replies);
    }
    if (cmd.name == "STOR")
    {
        vector<string> targets;
        vector<FTPReply> replies;
        for (size_t i = 0; i < cmd.args.size(); ++i)
        {
            const string& local = cmd.args[i];
            size_t pos = local.find_last_of("/\\");  
            string remote = (pos == string::npos) ? local : local.substr(pos + 1);
            targets.push_back(local + " -> " + remote);
            replies.push_back(uploadFile(local, remote));
        }
        return summarizeBatch(cmd.name, targets, replies);
    }
    return FTPReply(500, "Unknown command: " + cmd.name);
}

FTPReply FTPClient::transact(const string& verb, const string& arg)
{
    if (!isConnected())
    {
        return FTPReply(503, "Not connected. Use OPEN first.");
    }
    const string request = buildRequest(verb, arg);
    size_t sent = 0;
    while (sent < request.size())
    {
        int n = sendStringRequest(request.substr(sent));
        if (n <= 0)
        {
            return handleDisconnect("send failed");
        }
        sent += (size_t)n;
    }
    return readReply();
}

FTPReply FTPClient::readReply()
{
    char buf[1024];

    int n = recvGetLine(buf, sizeof(buf));                  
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

    if (code == 421)                         
    {
        closeAll();
        message += " (connection closed)";
    }
    return FTPReply(code, message);
}

FTPReply FTPClient::openConnection(const string& hostname, unsigned short port)
{
    
    if (isConnected())
    {
        return FTPReply(503, "Already connected. Use QUIT first.");
    }

    if (!open(hostname, port))              
    {
        localsocket.close();                
        ostringstream oss;
        oss << "Failed to connect to " << hostname << ":" << port;
        return FTPReply(421, oss.str());
    }
    host = hostname;

    FTPReply reply = readReply();
    if (reply.code == 120)
    {
        reply = readReply();
    }
    if (reply.code != 220)
    {
        closeAll();
        return reply;
    }
    state = CONNECTED;
    // Nối login vào sau open luôn cho tiện
    string username;
    string password;
    cout << "Please enter Username:" << endl;
    getline(cin,username);
    cout << "Please enter Password:" << endl;
    getline(cin,password);
    FTPReply loginReply = login(username,password);
    loginReply.data = "Server greeting: " + reply.message +
                      (loginReply.data.empty() ? "" : "\n" + loginReply.data);
    return loginReply;
}

FTPReply FTPClient::login(const string& user, const string& pass)
{
    if (state == DISCONNECTED) return FTPReply(503, "Not connected. Use OPEN first.");
    if (state == LOGGED_IN)    return FTPReply(503, "Already logged in.");

    FTPReply reply = transact("USER", user);
    if (reply.code == 331)                   
    {
        reply = transact("PASS", pass);
    }
    if (reply.code == 230 && state != DISCONNECTED)
    {
        state = LOGGED_IN;
    }
    return reply;
}

FTPReply FTPClient::changeDirectory(const string& pathname)
{
    if (state != LOGGED_IN) return notLoggedInReply();
    return transact("CWD", pathname);
}


FTPReply FTPClient::makeDirectory(const string& pathname)
{
    if (state != LOGGED_IN) return notLoggedInReply();
    return transact("MKD", pathname);
}

FTPReply FTPClient::enterPassiveMode()
{
    if (state != LOGGED_IN) return notLoggedInReply();

    closeDataSocket();                       

    FTPReply reply = transact("PASV");
    if (reply.code != 227)
    {
        return reply;                       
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


FTPReply FTPClient::listDirectory()
{
    if (state != LOGGED_IN) return notLoggedInReply();

    FTPReply r = ensureDataConnection();
    if (!r.isSuccess()) return r;

    r = transact("LIST");
    if (r.code != 125 && r.code != 150)
    {
        closeDataSocket();
        return r;                            
    }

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
                if (buf[i] != '\r') listing += buf[i];   
            }
        }
    }
    catch (SocketException&)
    {
        failed = true;
    }
    closeDataSocket();

    FTPReply done = readReply();             
    if (failed)
    {
        return FTPReply(426, "Connection closed, transfer aborted. (" + done.message + ")", listing);
    }
    done.data = listing;
    return done;
}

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

    r = transact("STOR", remoteName);
    if (r.code != 125 && r.code != 150)
    {
        closeDataSocket();
        return r;                            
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
    closeDataSocket();                      

    FTPReply done = readReply();             
    if (failed)
    {
        return FTPReply(426, "Connection closed, transfer aborted. (" + done.message + ")");
    }
    return done;
}

FTPReply FTPClient::deleteFile(const string& filename)
{
    if (state != LOGGED_IN) return notLoggedInReply();
    return transact("DELE", filename);
}

FTPReply FTPClient::quitSession()
{
    if (!isConnected())
    {
        return FTPReply(221, "No active connection. Goodbye.");
    }
    FTPReply reply = transact("QUIT");
    bool lost = (reply.code == 421);         
    closeAll();                              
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

string FTPClient::buildRequest(const string& verb, const string& arg)
{
    string req = verb;
    if (!arg.empty())
    {
        req += " " + arg;
    }
    return req + "\r\n";
}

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
        size_t d = msg.find_first_of("0123456789");        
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
        dataHost = host;                     
    }
    dataPort = (unsigned short)(v[4] * 256 + v[5]);
    return true;
}

// Neu chua co data connection thi tu thuc hien PASV
FTPReply FTPClient::ensureDataConnection()
{
    if (dataConnected)
    {
        return FTPReply(200, "Data connection ready.");
    }
    return enterPassiveMode();
}


FTPReply FTPClient::notLoggedInReply()
{
    if (state == DISCONNECTED)
    {
        return FTPReply(503, "Not connected. Use OPEN first.");
    }
    return FTPReply(530, "Not logged in. Use LOGIN first.");
}


FTPReply FTPClient::handleDisconnect(const string& reason)
{
    closeAll();
    return FTPReply(421, "Connection lost / service unavailable (" + reason + "). Local socket closed.");
}

void FTPClient::closeDataSocket()
{
    dataSocket.close();                     
    dataConnected = false;
}

void FTPClient::closeAll()
{
    closeDataSocket();
    TcpClient::close();                      
    state = DISCONNECTED;
}
