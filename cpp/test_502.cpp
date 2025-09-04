#include <unistd.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <cstdio>
#include <cstdlib>
#include <thread>
#include <chrono>

#include <sstream>

#include <iostream>

#include "../include/500/ydApi.h"
#include "../include/500/ydUtil.h"
#include "../include/500/ydError.h"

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


		printf("Holding data:");
		YDExtendedHoldingFilter filter;
		memset(&filter, 0, sizeof(YDExtendedHoldingFilter));


	    int count = m_pApi->findExtendedHoldings(&filter, 0, nullptr);
		printf("Found %d positions\n", count);

		const YDExtendedHolding *positions[count];
		m_pApi->findExtendedHoldings(&filter, count, positions);
		for (int i = 0; i < count; ++i)
		{
			const YDExtendedHolding *holding = positions[i];
			printf("Index %d: AccountRef=%d, InstrumentID=%s, TotalHolding=%d, MaxSellVolume=%d\n",
				i, 
				holding->m_pAccountInstrumentInfo->m_pAccount->AccountRef,
				holding->m_pAccountInstrumentInfo->m_pInstrument->InstrumentID,
				holding->TotalHolding.Holding,
				m_pApi->getMaxSellVolume(holding)
			);
		}

		printf("Risk data:");
		for(int i = 0; i < m_pApi->getGeneralRiskParamCount(); i++) {
			const YDGeneralRiskParam *param = m_pApi->getGeneralRiskParam(i);
			printf("Index %d: Type=%d, AccountRef=%d, ExtendedRef=%d, IntValue1=%d\n",
				i, 
				param->GeneralRiskParamType, 
				param->AccountRef, 
				param->ExtendedRef, 
				param->IntValue1);
			}
		
		const char *clientInfo = "my custom client info";
		int loginOption = 49;

		m_pApi->setRelayContext1(clientInfo, loginOption);
		
		// buy
		m_pInstrument=m_pApi->getInstrumentByID("600001.SH");

		YDInputOrder inputOrder;
		memset(&inputOrder,0,sizeof(inputOrder));
		inputOrder.YDOrderFlag=YD_YOF_Normal;
		inputOrder.OrderType=YD_ODT_Limit;
		inputOrder.Direction=YD_D_Buy;
		inputOrder.OffsetFlag=YD_OF_Open;
		inputOrder.HedgeFlag=YD_HF_Speculation;
        
		inputOrder.Price=m_pInstrument->m_pMarketData->LowerLimitPrice;
		inputOrder.OrderVolume=m_pInstrument->QtyUnit;
		inputOrder.OrderRef=100;
		inputOrder.OrderGroupID=0;
		printf("Inserting order: InstrumentID=%s, Price=%.3f, Volume=%d\n",
			m_pInstrument->InstrumentID, inputOrder.Price, inputOrder.OrderVolume);

		// sell
		m_pInstrument=m_pApi->getInstrumentByID("600000.SH");

		YDInputOrder inputOrder2;
		memset(&inputOrder2,0,sizeof(inputOrder2));
		inputOrder2.YDOrderFlag=YD_YOF_Normal;
		inputOrder2.OrderType=YD_ODT_Limit;
		inputOrder2.Direction=YD_D_Sell;
		inputOrder2.OffsetFlag=YD_OF_Close;
		inputOrder2.HedgeFlag=YD_HF_Speculation;

		inputOrder2.Price=m_pInstrument->m_pMarketData->UpperLimitPrice;
		inputOrder2.OrderVolume=m_pInstrument->QtyUnit;
		inputOrder2.OrderRef=101;
		inputOrder2.OrderGroupID=0;
		printf("Inserting order: InstrumentID=%s, Price=%.3f, Volume=%d\n",
			m_pInstrument->InstrumentID, inputOrder2.Price, inputOrder2.OrderVolume);
				
	}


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