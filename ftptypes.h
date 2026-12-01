#ifndef FTPTYPES_H_INCLUDED
#define FTPTYPES_H_INCLUDED

#include <string>
#include <vector>

using namespace std;

/*
 * Trang thai phien lam viec cua FTPClient
 */
enum SessionState
{
    DISCONNECTED,   // chua mo ket noi (hoac da dong / bi mat ket noi)
    CONNECTED,      // da mo control connection, chua dang nhap
    LOGGED_IN       // da dang nhap thanh cong
};

/*
 * Phan hoi FTPClient tra ve cho FTPCLI.
 *  - code    : ma phan hoi (ma FTP that tu server, hoac ma do Client tu tao khi loi cuc bo:
 *              500/501 sai lenh/cu phap, 503/530 sai trinh tu, 550 loi file cuc bo,
 *              421 mat ket noi, 425 khong mo duoc data connection)
 *  - message : noi dung phan hoi (da bo ma o dau dong)
 *  - data    : du lieu kem theo (vd: danh sach thu muc cua lenh LIST)
 */
struct FTPReply
{
    int    code;
    string message;
    string data;

    FTPReply() : code(0) {}
    FTPReply(int c, const string& m, const string& d = "") : code(c), message(m), data(d) {}

    // 1xx, 2xx, 3xx: phan hoi tich cuc; 4xx, 5xx: loi
    bool isSuccess() const { return code >= 100 && code < 400; }
};

/*
 * Lenh nguoi dung nhap, sau khi tach: name (chu HOA) + args
 */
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

    // Kiem tra so luong tham so cua tung lenh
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
