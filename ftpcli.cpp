#include "ftpcli.h"
#include <iostream>
#include <cstdlib>
#include <cctype>

FTPCLI::FTPCLI():CmdLineInterface("FTP>")
{
    cout << "Simple FTP Client v1.0" << endl << endl;
    initCmd();
}

// Dang ky 1 lenh voi ca 2 cach go: chu HOA (OPEN) va chu thuong (open)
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
    // Cac lenh FTP deu duoc chuyen cho FTPClient xu ly
    addCmdBothCases("OPEN",  CLI_CAST(&FTPCLI::doCommand));   // UC09
    addCmdBothCases("LOGIN", CLI_CAST(&FTPCLI::doLogin));   // UC05
    addCmdBothCases("CWD",   CLI_CAST(&FTPCLI::doCWD));   // UC06
    addCmdBothCases("MKD",   CLI_CAST(&FTPCLI::doMKD));   // UC07
    addCmdBothCases("PASV",  CLI_CAST(&FTPCLI::doCommand));   // UC01
    addCmdBothCases("LIST",  CLI_CAST(&FTPCLI::doCommand));   // UC02
    addCmdBothCases("STOR",  CLI_CAST(&FTPCLI::doCommand));   // UC03
    addCmdBothCases("DELE",  CLI_CAST(&FTPCLI::doCommand));   // UC04
    addCmdBothCases("QUIT",  CLI_CAST(&FTPCLI::doQuit));      // UC08
    addCmdBothCases("HELP",  CLI_CAST(&FTPCLI::doHelp));
}

/*
   Chuyen nguyen lenh cho FTPClient, roi hien thi ket qua
*/
void FTPCLI::doCommand(string cmd_argv[], int cmd_argc)
{
    displayReply(client.executeCommand(cmd_argv, cmd_argc));
}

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
        displayError(FTPReply(501, "Syntax error. Usage: CWD pathname"));
        return;
    }
    FTPReply reply = client.changeDirectory(cmd_argv[1]);
    displayReply(reply);
}

void FTPCLI::doMKD(string cmd_argv[], int cmd_argc){
    if (cmd_argc != 2)
    {
        displayError(FTPReply(501, "Syntax error. Usage: MKD pathname"));
        return;
    }
    FTPReply reply = client.makeDirectory(cmd_argv[1]);
    displayReply(reply);
}
/*
   QUIT: gui QUIT, in thong bao, dong socket, roi ket thuc ung dung (UC08).
   Neu sai cu phap (501) thi giu nguyen hien trang chuong trinh.
*/
void FTPCLI::doQuit(string cmd_argv[], int cmd_argc)
{
    FTPReply reply = client.executeCommand(cmd_argv, cmd_argc);
    displayReply(reply);
    if (reply.code != 501)
    {
        cout << "Chuong trinh ket thuc" << endl;
        exit(0);    // CmdLineInterface khong cho lop con dung vong lap, nen thoat truc tiep
    }
}

void FTPCLI::doHelp(string cmd_argv[], int cmd_argc)
{
    cout << "Please use the following commands (upper or lower case):" << endl;
    cout << "- open  hostname [port]       Open connection to FTP server (default port 21)" << endl;
    cout << "- login username password     Log in to the server" << endl;
    cout << "- cwd   pathname              Change working directory on the server" << endl;
    cout << "- mkd   pathname              Create a new directory on the server" << endl;
    cout << "- pasv                        Enter Passive Mode (open data connection)" << endl;
    cout << "- list                        List the current directory" << endl;
    cout << "- stor  localfile [remote]    Upload a file to the server" << endl;
    cout << "- dele  filename              Delete a file on the server" << endl;
    cout << "- help                        View command usage" << endl;
    cout << "- quit                        Close connection and quit program" << endl;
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

void FTPCLI::displayError(const FTPReply& reply)
{
    cout << "Error " << reply.code << ": " << reply.message << endl;
}
