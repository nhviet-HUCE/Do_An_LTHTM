#include "ftpcli.h"
#include <iostream>
#include <cstdlib>
#include <cctype>

FTPCLI::FTPCLI():CmdLineInterface("FTP>")
{
    cout << "Simple FTP Client v1.0"<< endl;
    cout << "Nhap lenh help de xem huong dan su dung chuong trinh" << endl << endl;
    initCmd();
}


void FTPCLI::addCmdBothCases(const string& name, CLI_CMD_FUNC f)
{
    string lower = name;
    for (size_t i = 0; i < lower.size(); i++)
    {
        lower[i] = (char)tolower((unsigned char)lower[i]);
    }
    addCmd(name, f);
    addCmd(lower, f);
}

void FTPCLI::initCmd()
{
    
    addCmdBothCases("OPEN",  CLI_CAST(&FTPCLI::doCommand));  
    addCmdBothCases("LOGIN", CLI_CAST(&FTPCLI::doLogin));   
    addCmdBothCases("CWD",   CLI_CAST(&FTPCLI::doCWD));   
    addCmdBothCases("MKD",   CLI_CAST(&FTPCLI::doMKD));    
    addCmdBothCases("PASV", CLI_CAST(&FTPCLI::passivemode));
    
    // 1 dòng mẫu cũ thôi, để sau lỗi còn format lại được mấy cái kia về form cũ
    // addCmdBothCases("LIST",  CLI_CAST(&FTPCLI::doCommand));  
    addCmdBothCases("LIST",  CLI_CAST(&FTPCLI::doList));  
    addCmdBothCases("STOR",  CLI_CAST(&FTPCLI::doUpload));    
    addCmdBothCases("DELE",  CLI_CAST(&FTPCLI::doDele)); 
    addCmdBothCases("QUIT",  CLI_CAST(&FTPCLI::doQuit));      
    addCmdBothCases("HELP",  CLI_CAST(&FTPCLI::doHelp));
}

void FTPCLI::doList(string cmd_argv[], int cmd_argc)
{
    if (cmd_argc != 1)
    {
        displayError(FTPReply(501, "Syntax error. Usage: LIST"));
        return;
    }

    displayReply(client.listDirectory());
}

void FTPCLI::displayReply(const FTPReply& reply)
{
    if (!reply.isSuccess())
    {
        displayError(reply);
        return;
    }
    cout << reply.code << " " << reply.message << endl;
    if (!reply.data.empty())
    {
        cout << reply.data;
        if (reply.data[reply.data.size() - 1] != '\n') cout << endl;
    }
}

void FTPCLI::doCommand(string cmd_argv[], int cmd_argc)
{
    displayReply(client.executeCommand(cmd_argv, cmd_argc));
}

void FTPCLI::doQuit(string cmd_argv[], int cmd_argc)
{
    FTPReply reply = client.executeCommand(cmd_argv, cmd_argc);
    displayReply(reply);
    if (reply.code != 501)
    {
        cout << "Chuong trinh ket thuc" << endl;
        exit(0);    
    }
}

void FTPCLI::doHelp(string cmd_argv[], int cmd_argc)
{
    cout << "HUONG DAN SU DUNG: Luon bat dau bang lenh OPEN " << endl;
    cout << "- open  hostname(ip address) [port]       Mo ket noi toi server (port mac dinh 21)" << endl;
    cout << "- login username password     Dung khi can dang nhap lai vao chuong trinh" << endl;
    cout << "- cwd   [ten thu muc hoac duong dan day du]      Doi sang thu muc lam viec tuong ung " << endl;
    cout << "- mkd   [ten thu muc hoac duong dan day du]      Tao thu muc moi" << endl;
    // cout << "- PASV                        Enter Passive Mode (open data connection)" << endl;
    cout << "- list                        Tra ve danh sach cac tai nguyen trong thu muc hien tai" << endl;
    cout << "- stor  [ten_file_muon_tai] [ten_file_tren_sv]     Tai file len thu muc lam viec trong server" << endl;
    cout << "- dele  [ten_file]              Xoa file tuong ung trong thu muc lam viec tren server" << endl;
    cout << "- help                        Xem huong dan su dung cac lenh" << endl;
    cout << "- quit                        Thoat chuong trinh" << endl;
}

void FTPCLI::displayError(const FTPReply& reply)
{
    cout << "Error " << reply.code << ": " << reply.message << endl;
}

// 3 Hàm của Vũ thêm vào, cần chạy lại để thử nghiệm
void FTPCLI::doLogin(string cmd_argv[], int cmd_argc)
{
    if (cmd_argc != 3)
    {
        displayError(FTPReply(501, "Syntax error. Usage: login username password"));
        return;
    }
    FTPReply reply = client.login(cmd_argv[1], cmd_argv[2]);
    displayReply(reply);
}

void FTPCLI::doCWD(string cmd_argv[], int cmd_argc){
    if (cmd_argc != 2)
    {
        displayError(FTPReply(501, "Syntax error. Usage: cwd pathname"));
        return;
    }
    FTPReply reply = client.changeDirectory(cmd_argv[1]);
    displayReply(reply);
}

void FTPCLI::doMKD(string cmd_argv[], int cmd_argc){
    if (cmd_argc != 2)
    {
        displayError(FTPReply(501, "Syntax error. Usage: mkd pathname"));
        return;
    }
    FTPReply reply = client.makeDirectory(cmd_argv[1]);
    displayReply(reply);
}

// Passive mode
void FTPCLI::passivemode(string cmd_argv[], int cmd_argc)
{

    if (cmd_argc != 1)
    {
        displayError(FTPReply(501, "Syntax error. Usage: pasv"));
        return;
    }

    displayReply(client.enterPassiveMode());
}

// up file
void FTPCLI::doUpload(string cmd_argv[], int cmd_argc)
{
    if (cmd_argc != 2 && cmd_argc != 3)
    {
        displayError(FTPReply(501, "Syntax error. Usage: stor localfile [remotename]"));
        return;
    }

    string local_name = cmd_argv[1];
    string remote;

    if (cmd_argc == 3)
    {
        remote = cmd_argv[2];
    }
    else
    {
        size_t pos = local_name.find_last_of("/\\");
        remote = (pos == string::npos) ? local_name : local_name.substr(pos + 1);
    }

    displayReply(client.uploadFile(local_name, remote));
}

// xoa file
void FTPCLI::doDele(string cmd_argv[], int cmd_argc)
{
    if (cmd_argc != 2)
    {
       displayError(FTPReply(501, "Syntax error. Usage: dele <filename>")); 
    }
    displayReply(client.deleteFile(cmd_argv[1]));
}
