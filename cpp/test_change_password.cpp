#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

#include "../include/500/ydApi.h"
#include "../include/500/ydError.h"

class MyYDListener: public YDListener
{
private:
	YDExtendedApi *m_pApi;
	const char *m_username,*m_password;
	const YDInstrument *m_pInstrument;

public:
	MyYDListener(YDExtendedApi *pApi,const char *username,const char *password)
	{
		m_pApi=pApi;
		m_username=username;
		m_password=password;
	}

	virtual void notifyEvent(int apiEvent)
	{
		printf("Event:%d\n", apiEvent);
	}



    virtual void notifyReadyForLogin(bool hasLoginFailed)
	{
		if (!m_pApi->login(m_username,m_password,NULL,NULL))
		{
			printf("can not login\n");
			exit(1);
		}
	}
	virtual void notifyLogin(int errorNo, int maxOrderRef, bool isMonitor)
	{
		if (errorNo==0)
		{
			printf("login successfully\n");
		}
		else
		{
			printf("login failed, errorNo=%d\n",errorNo);
			exit(1);
		}
	}

	virtual void notifyChangePassword(int errorNo)
	{
		if (errorNo == 0)
		{
			printf("change password successfullly\n");
		}
		else
		{
			printf("change password failed, errorNo=%d\n", errorNo);
		}
	}

	virtual void notifyExtendedAccount(const YDExtendedAccount *pAccount)
	{
		printf("notifyExtendedAccount: Withdraw=%f, Deposit=%f\n",
			pAccount->m_pAccount->Withdraw, pAccount->m_pAccount->Deposit);
	}

	virtual void notifyCaughtUp(void)
	{
		printf("notifyCaughtUp.\n");

		
		for(int i = 0; i < m_pApi->getAccountCount(); i++)
		{
			const YDAccount *pAccount = m_pApi->getAccount(i);
			const YDExtendedAccount *extAccount = m_pApi->getExtendedAccount(pAccount);
			
			printf("AccountID=%s\n", pAccount->AccountID);
			printf("Usbale=%f\n", extAccount->usable());

			//const YDAccount *pAccount = extAccount->m_pAccount;
			//m_pApi->alterMoney(pAccount, YD_AM_DepositTo, 1000000000000);

			//m_pApi->changePassword(pAccount->AccountID, "", "123");
			//m_pApi->alterMoney(pAccount, YD_AM_TryWithdraw, 5000);
			//m_pApi->alterMoney(pAccount, YD_AM_DepositTo, 10000000);
		}

	}

	virtual void notifyResponse(int errorNo,int requestType)
	{
		if (errorNo == 0)
		{
			printf("notifyResponse: requestType=%d, success\n", requestType);
		}
		else
		{
			printf("notifyResponse: requestType=%d, errorNo=%d\n", requestType, errorNo);
		}
	}

	virtual void notifyGroupMaxOrderRef(const int groupMaxOrderRef[]) {}

	virtual void notifyOrder(const YDOrder *pOrder,const YDInstrument *pInstrument,const YDAccount *pAccount){}

};

void startMyExample(const char *configFilename,const char *username,const char *password)
{
	YDExtendedApi *pApi=makeYDExtendedApi(configFilename);
	if (pApi==NULL)
	{
		printf("can not create API\n");
		exit(1);
	}
	MyYDListener *pListener=new MyYDListener(pApi,username,password);
	if (!pApi->start(pListener))
	{
		printf("can not start API\n");
		exit(1);
	}
}

int main(int argc, char *argv[])
{
	if (argc != 4)
	{
		printf("%s <config file> <username> <password>\n", argv[0]);
		return 1;
	}
	const char *configFilename = "../config/config_mysql_sse.txt";
	const char *username = "admin";
	const char *password = "admin";

	startMyExample(configFilename, username, password);

	const char *configFilename2 = "../config/config_mysql_szse.txt";
	const char *username2 = "admin";
	const char *password2 = "admin";
	startMyExample(configFilename2, username2, password2);
	

	for (;;)
	{
#ifdef WINDOWS
		Sleep(1000);
#else
		usleep(1000000);
#endif
	}
	return 0;
}