#ifndef FTPCLI_H_INCLUDED
#define FTPCLI_H_INCLUDED

#include "cli.h"
#include "ftpclient.h"


class FTPCLI : public CmdLineInterface {
private:
    FTPClient client;
public:
    FTPCLI();
    virtual void initCmd();
private:
    void addCmdBothCases(const string& name, CLI_CMD_FUNC f);   // dang ky ca chu HOA va chu thuong

    void doCommand(string cmd_argv[], int cmd_argc);   
    void doQuit(string cmd_argv[], int cmd_argc);      
    void doHelp(string cmd_argv[], int cmd_argc);

    void displayReply(const FTPReply& reply);
    void displayError(const FTPReply& reply);
};

#endif // FTPCLI_H_INCLUDED
