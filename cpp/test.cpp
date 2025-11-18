#include <unistd.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../include/486_75/ydApi.h"
#include "../include/486_75/ydUtil.h"
#include "../include/486_75/ydError.h"

class MyYDListener: public YDListener
{
private:
	YDExtendedApi *m_pApi;
	const char *m_username,*m_password;
	const YDInstrument *m_pInstrument;
	const YDInstrument *ydInstrument;
	const YDExchange *ydExchange;
	const YDAccount *myAccount;

public:
	MyYDListener(YDExtendedApi *pApi,const char *username,const char *password)
	{
		m_pApi=pApi;
		m_username=username;
		m_password=password;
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
	virtual void notifyFinishInit(void)
	{
        printf("finish init.\n");
	}

    virtual void notifyCaughtUp(void)
	{
	    printf("finish caught up.\n");
		m_pApi->getInstrumentByID('')
		m_pApi->subscribe()
		printf("AccountID=%s\n", m_pApi->getMyAccount()->AccountID);
		while(true){
			m_pApi->recalcMarginAndPositionProfit();
			m_pApi->recalcPositionMarketValue();
			printf("Usable=%f\n", m_pApi->getExtendedAccount(m_pApi->getMyAccount())->usable());
			printf("Margin=%f\n", m_pApi->getExtendedAccount(m_pApi->getMyAccount())->Margin);
			sleep(15);

		}
			
		//printf("Usbale=%f\n", pAccount->usable());


	}


	// virtual void notifyOrder(const YDOrder *pOrder,const YDInstrument *pInstrument,const YDAccount *pAccount)
	// {
	// 	char timeStr[12];
	// 	printf("notifyOrder_YDOrder:Direction=%c, OffsetFlag=%c, HedgeFlag=%c, ConnectionSelectionType=%c, Price=%.2f, OrderVolume=%d, OrderRef=%d, OrderType=%c, YDOrderFlag=%c, ConnectionID=%d, RealConnectionID=%d, ErrorNo=%d, ExchangeRef=%d, OrderSysID=%lld, OrderStatus=%d, TradeVolume=%d, InsertTime=%d, OrderLocalID=%lld, InsertTimeStamp=%s, CancelTimeStamp=%s, SessionID=%d\n",
	// 		pOrder->Direction, pOrder->OffsetFlag, pOrder->HedgeFlag,
	// 		pOrder->ConnectionSelectionType, pOrder->Price,
	// 		pOrder->OrderVolume, pOrder->OrderRef,
	// 		pOrder->OrderType, pOrder->YDOrderFlag,
	// 		pOrder->ConnectionID, pOrder->RealConnectionID,
	// 		pOrder->ErrorNo, pOrder->ExchangeRef,
	// 		pOrder->OrderSysID, pOrder->OrderStatus,
	// 		pOrder->TradeVolume, pOrder->InsertTime,
	// 		pOrder->OrderLocalID, timeStamp2String(pOrder->InsertTimeStamp, timeStr),
	// 		pOrder->CancelTimeStamp, pOrder->SessionID);
	// }

	virtual void notifyCombPosition(const YDCombPosition *pCombPosition,const YDCombPositionDef *pCombPositionDef,const YDAccount *pAccount)
	{
		printf("notifyCombPosition_YDCombPosition: AccountRef=%i, CombPositionRef=%d, CombPositionDetailID=%d, Position=%d\n",
			pCombPosition->AccountRef, pCombPosition->CombPositionRef, pCombPosition->Position, pCombPosition->CombPositionDetailID);
	}

	virtual void notifyCombPositionOrder(const YDOrder *pOrder,const YDCombPositionDef *pCombPositionDef,const YDAccount *pAccount)
	{
		printf("Comb Position Order: OrderRef=%d, CombPositionID=%d, CombPositionID=%s, Volume=%d\n",
			pOrder->OrderRef, pOrder->CombPositionDetailID, pCombPositionDef->CombPositionID, pOrder->OrderVolume);
	}

	virtual void notifyResponse(int errorNo, int requestType)
	{
		printf("Error Number: %d, Request Type: %d\n", errorNo, requestType);
	}
	void notifyChangePassword(int errorNo)
	{
		printf("Password changed, Error number: %d\n", errorNo);
	}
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

	startMyExample(argv[1], argv[2], argv[3]);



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