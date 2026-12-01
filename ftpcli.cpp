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
    addCmdBothCases("USER", CLI_CAST(&FTPCLI::doCommand));    // UC05
    addCmdBothCases("PASS", CLI_CAST(&FTPCLI::doCommand));    // UC05
    addCmdBothCases("CWD",   CLI_CAST(&FTPCLI::doCommand));   // UC06
    addCmdBothCases("MKD",   CLI_CAST(&FTPCLI::doCommand));   // UC07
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
    cout << "- OPEN  hostname [port]       Open connection to FTP server (default port 21)" << endl;
    cout << "- USER  username              Send username to FTP server" << endl;
    cout << "- PASS  password              Send password to FTP server" << endl;
    cout << "- CWD   pathname              Change working directory on the server" << endl;
    cout << "- MKD   pathname              Create a new directory on the server" << endl;
    cout << "- PASV                        Enter Passive Mode (open data connection)" << endl;
    cout << "- LIST                        List the current directory" << endl;
    cout << "- STOR  localfile [remote]    Upload a file to the server" << endl;
    cout << "- DELE  filename              Delete a file on the server" << endl;
    cout << "- HELP                        View command usage" << endl;
    cout << "- QUIT                        Close connection and quit program" << endl;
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
