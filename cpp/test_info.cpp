#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <cstring>
#include "../include/500/ydApi.h"
#include "../include/500/ydError.h"


class MyYDListener: public YDListener
{
private:
	YDExtendedApi *m_pApi;
	const char *m_username,*m_password;
	const YDInstrument *m_pInstrument;
	const YDExtendedHolding *m_pExtendedHolding;
	YDLongOrderSysID last_order_sys_id;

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
	virtual void notifyCaughtUp(void)
	{
		printf("Caught up.\n\n");
		YDExtendedPositionFilter filter;
		memset(&filter, 0, sizeof(YDExtendedPositionFilter));
		filter.PositionDate = -1;
		filter.PositionDirection = -1;
		filter. HedgeFlag = -1;

	    YDQueryResult<YDExtendedPosition>* res =m_pApi->findExtendedPositions(&filter);
		
		for (int i = 0; i < res->getCount(); ++i) {
			const YDExtendedPosition* p = res->get(i);
			if (!p) continue;

			printf("[%d] %s Dir=%d Hedge=%d Pos=%d\n",
				i,
				p->getInstrument()->InstrumentID,
				p->PositionDirection,
				p->HedgeFlag,
				p->Position);
		}
		m_pApi->disconnect();		

	}

	virtual void notifyEvent(int apiEvent)
	{
		printf("Event:%d", apiEvent);
	}

	virtual void notifyTradingSegment(const YDExchange *pExchange, int segmentTime)
	{
		printf("\nTrading Segment: %s %d", pExchange->ExchangeID, segmentTime);
		char buf[20];
		memset(buf, 0, sizeof(buf));
		m_pApi->timeID2String(segmentTime, buf);
		printf(" (%s)", buf);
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