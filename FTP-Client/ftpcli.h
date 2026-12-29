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
    void doCommand(string cmd_argv[], int cmd_argc);  // cho Open, fallback neu viet cac 
                                                        // lenh khac fall
    void doLogin(string cmd_argv[], int cmd_argc);
    void doCWD(string cmd_argv[], int cmd_argc);
    void doMKD(string cmd_argv[], int cmd_argc);
    void doQuit(string cmd_argv[], int cmd_argc); 

    void doUpload(string cmd_argv[], int cmd_argc);      
    void doList(string cmd_argv[], int cmd_argc); 
    void doDele(string cmd_argv[], int cmd_argc); 
    void passivemode(string cmd_argv[], int cmd_argc);

    void doHelp(string cmd_argv[], int cmd_argc);
    void displayReply(const FTPReply& reply);
    void displayError(const FTPReply& reply);
};

#endif // FTPCLI_H_INCLUDED
