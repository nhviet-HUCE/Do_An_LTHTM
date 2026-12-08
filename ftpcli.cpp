#include "ftpcli.h"
#include <iostream>
#include <cstdlib>
#include <cctype>

FTPCLI::FTPCLI():CmdLineInterface("FTP>")
{
    cout << "Simple FTP Client v1.0, goi " << " help" << "de xem huong dan su dung chuong trinh!" << endl;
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
    addCmdBothCases("LOGIN", CLI_CAST(&FTPCLI::doCommand));   
    addCmdBothCases("CWD",   CLI_CAST(&FTPCLI::doCommand));   
    addCmdBothCases("MKD",   CLI_CAST(&FTPCLI::doCommand));  
    addCmdBothCases("PASV",  CLI_CAST(&FTPCLI::doCommand));   
    addCmdBothCases("LIST",  CLI_CAST(&FTPCLI::doCommand));  
    addCmdBothCases("STOR",  CLI_CAST(&FTPCLI::doCommand));   
    addCmdBothCases("DELE",  CLI_CAST(&FTPCLI::doCommand));   
    addCmdBothCases("QUIT",  CLI_CAST(&FTPCLI::doQuit));      
    addCmdBothCases("HELP",  CLI_CAST(&FTPCLI::doHelp));
}

void FTPCLI::displayReply(const FTPReply& reply)
{
    if (!reply.isSuccess())
    {
        displayError(reply);
    }
    else
    {
        cout << reply.code << " " << reply.message << endl;
    }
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

void FTPCLI::doHelp(string[], int)
{
    cout << "HUONG DAN SU DUNG" << endl;
    cout << "- OPEN  dia_chi_server [cong]      Mo ket noi va dang nhap (default port 21)" << endl;
    cout << "- LOGIN username password     Dang nhap lai vao server" << endl;
    cout << "- CWD   [ten_folder]           Doi thu muc lam viec sang dia diem tuong ung" << endl;
    cout << "- MKD   [ten_folder] [ten_folder_2] ...  Tao mot hoac nhieu thu muc moi" << endl;
    // cout << "- PASV                        Enter Passive Mode (open data connection)" << endl;
    cout << "- LIST                        Liet ke cac thanh phan trong thu muc lam viec hien tai" << endl;
    cout << "- STOR  ten_file [ten_file_2] ... [ten_file_n]     Tai nhieu file len server (ten dich lay tu ten file)" << endl;
    cout << "- DELE  ten_file [ten_file_2] ... [ten_file_n]     Xoa mot hoac nhieu file tren server" << endl;
    cout << "- HELP                        Xem huong dan su dung cau lenh" << endl;
    cout << "- QUIT                        Thoat chuong trinh" << endl;
}



void FTPCLI::displayError(const FTPReply& reply)
{
    cout << "Error " << reply.code << ": " << reply.message << endl;
}
