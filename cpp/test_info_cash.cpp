#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <cstring>
#include "../include/502/ydApi.h"
#include "../include/502/ydError.h"


class MyYDListener: public YDListener, public YDExtendedListener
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
		// YDExtendedHoldingFilter filter;
		// memset(&filter, 0, sizeof(YDExtendedHoldingFilter));
		// filter.pInstrument = NULL;
		// filter.pProduct = NULL;
		// filter.pExchange = NULL;
		// filter.pAccount = NULL;

	    // YDQueryResult<YDExtendedHolding>* res =m_pApi->findExtendedHoldings(&filter);
		
		// for (int i = 0; i < res->getCount(); ++i) {
		// 	const YDExtendedHolding* p = res->get(i);
		// 	if (!p) continue;

		// 	printf("[%d] %s Pos=%d\n",
		// 		i,
		// 		p->m_pAccountInstrumentInfo->m_pInstrument->InstrumentID,
		// 		p->TotalHolding.Holding);
		// }

		const YDBrokerageFeeRate *rate = m_pApi->getInstrumentBrokerageFeeRate(m_pApi->getInstrumentByID("600000.SH"), 0, 0, NULL);
		printf("Brokerage Fee Rate: SubProductClass=%d, YDOrderFlag=%d, Direction=%d, "
			"RateByAmount=%.2f, RateByVolume=%.2f, MaxValue=%.2f, MinValue=%.2f, InstrumentID=%s, ProductID=%s, ExchangeID=%s\n",
			rate->SubProductClass,
			rate->YDOrderFlag,
			rate->Direction,
			rate->RatePiece.RateByAmount,
			rate->RatePiece.RateByVolume,
			rate->RatePiece.MaxValue,
			rate->RatePiece.MinValue,
			rate->m_pInstrument->InstrumentID,
			rate->m_pProduct->ProductID,
			rate->m_pExchange->ExchangeID
);
			
		printf("count=%d\n", m_pApi->getBrokerageFeeRateCount());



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

	virtual void notifyExtendedHolding(const YDExtendedHolding *pExtendedHolding)
	{
		printf("\nToday Holding: %s Holding=%d BuyFrozen=%d SellFrozen=%d TotalCost=%.2f BuyFrozenCost=%.2f\n",
			 pExtendedHolding->m_pAccountInstrumentInfo->m_pInstrument->InstrumentID,
			 pExtendedHolding->HoldingPiece[1].Holding,
			 pExtendedHolding->HoldingPiece[1].BuyFrozen,
			 pExtendedHolding->HoldingPiece[1].SellFrozen,
			 pExtendedHolding->HoldingPiece[1].TotalCost,
			 pExtendedHolding->HoldingPiece[1].BuyFrozenCost);

		printf("\nTotal Holding: %s Holding=%d BuyFrozen=%d SellFrozen=%d TotalCost=%.2f BuyFrozenCost=%.2f\n",
			 pExtendedHolding->m_pAccountInstrumentInfo->m_pInstrument->InstrumentID,
			 pExtendedHolding->TotalHolding.Holding,
			 pExtendedHolding->TotalHolding.BuyFrozen,
			 pExtendedHolding->TotalHolding.SellFrozen,
			 pExtendedHolding->TotalHolding.TotalCost,
			 pExtendedHolding->TotalHolding.BuyFrozenCost
		);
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
	if (!pApi->startExtended(pListener,pListener))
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