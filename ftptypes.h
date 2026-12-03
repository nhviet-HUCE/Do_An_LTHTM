#ifndef FTPTYPES_H_INCLUDED
#define FTPTYPES_H_INCLUDED

#include <string>
#include <vector>

using namespace std;


enum SessionState
{
    DISCONNECTED,   // chua mo ket noi 
    CONNECTED,      // da ket noi, chua dang nhap
    LOGGED_IN       // da dang nhap thanh cong
};

/*
 * Phan hoi FTPClient tra ve cho FTPCLI.
 *  - code    : ma phan hoi 

 *  - message : noi dung phan hoi 
 *  - data    : du lieu
 */
struct FTPReply
{
    int    code;
    string message;
    string data;

    FTPReply() : code(0) {}
    FTPReply(int c, const string& m, const string& d = "") : code(c), message(m), data(d) {}

   
    bool isSuccess() const { return code >= 100 && code < 400; }
};


struct FTPCommand
{
    string         name;
    vector<string> args;

    bool isKnown() const
    {
        return name == "OPEN" || name == "LOGIN" || name == "CWD"  ||
               name == "MKD"  || name == "PASV"  || name == "LIST" ||
               name == "STOR" || name == "DELE"  || name == "QUIT";
    }

    
    bool isValidSyntax() const
    {
        size_t n = args.size();
        if (name == "OPEN")  return n == 1 || n == 2;   // OPEN hostname [port]
        if (name == "LOGIN") return n == 2;              // LOGIN user password
        if (name == "CWD")   return n == 1;              // CWD pathname
        if (name == "MKD")   return n == 1;              // MKD pathname
        if (name == "DELE")  return n == 1;              // DELE filename
        if (name == "STOR")  return n == 1 || n == 2;    // STOR localfile [remotename]
        if (name == "PASV" || name == "LIST" || name == "QUIT") return n == 0;
        return false;
    }
};

#endif // FTPTYPES_H_INCLUDED
