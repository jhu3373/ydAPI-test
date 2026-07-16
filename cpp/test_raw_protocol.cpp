#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

#include "../include/486/ydApi.h"
#include "../include/486/ydError.h"
#include <string.h>
#include <sstream>
#include <arpa/inet.h>

//裸协议报单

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
        printf("Caught up.\n");

        unsigned char header[16]; 
        
        int header_len = m_pApi->getClientPacketHeader(YDApi::YD_CLIENT_PACKET_INSERT_NORMAL_ORDER,header, 16);
        if (header_len == 0) {
            fprintf(stderr, "获取报文头失败！\n");
            return;
        }

        int sock = socket(AF_INET, SOCK_DGRAM, 0);
        if (sock < 0) {
            fprintf(stderr, "创建socket失败！\n");
            return;
        }

        sockaddr_in server_addr;
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(6002);
        inet_pton(AF_INET, "192.168.21.132", &server_addr.sin_addr);

        send_order(sock, server_addr);
        send_order(sock, server_addr);
        close(sock);
    }

    void send_order(int sock, const sockaddr_in &server_addr){
        unsigned char packet[128] = {0};  // 初始化报文存储区
        unsigned char header[16];  
        int header_len = m_pApi->getClientPacketHeader(YDApi::YD_CLIENT_PACKET_INSERT_NORMAL_ORDER, header, 16);
        if (header_len == 0) {
            fprintf(stderr, "获取报文头失败！\n");
            return;
        }

        memcpy(packet, header, header_len);

        int instrumentRef = 1;
        memcpy(packet + 16, &instrumentRef, 4);

        uint8_t buySell = 0;
        packet[20] = buySell;

        uint8_t openClose = 0;
        packet[21] = openClose;

        uint8_t hedgeFlag = 1;
        packet[22] = hedgeFlag;

        uint8_t seatSelection = 0;
        packet[23] = seatSelection;

        double price = 17;
        memcpy(packet + 24, &price, 8);

        int volume = 1;
        memcpy(packet + 32, &volume, 4);

        int orderRef = 12345;
        memcpy(packet + 36, &orderRef, 4);

        uint8_t orderType = 0;
        packet[40] = orderType;

        printf("要发送的报文内容：\n");
        for (size_t i = 0; i < sizeof(packet); ++i) {
            printf("%02X ", packet[i]);
            if ((i + 1) % 8 == 0) printf("\n");
        }
        printf("\n");

        sendto(sock, packet, sizeof(packet), 0, (struct sockaddr*)&server_addr, sizeof(server_addr));
        printf("报单发送成功\n");
    }

    virtual void notifyOrder(const YDOrder *pOrder,const YDInstrument *pInstrument,const YDAccount *pAccount)
    {
        std::ostringstream oss;
        oss << "Direction: " << static_cast<int>(pOrder->Direction) << ", "
            << "OffsetFlag: " << static_cast<int>(pOrder->OffsetFlag) << ", "
            << "HedgeFlag: " << static_cast<int>(pOrder->HedgeFlag) << ", "
            << "ConnectionSelectionType: " << static_cast<int>(pOrder->ConnectionSelectionType) << ", "
            << "Price: " << pOrder->Price << ", "
            << "OrderVolume: " << pOrder->OrderVolume << ", "
            << "OrderRef: " << pOrder->OrderRef << ", "
            << "OrderType: " << static_cast<int>(pOrder->OrderType) << ", "
            << "YDOrderFlag: " << static_cast<int>(pOrder->YDOrderFlag) << ", "
            << "ConnectionID: " << static_cast<int>(pOrder->ConnectionID) << ", "
            << "RealConnectionID: " << static_cast<int>(pOrder->RealConnectionID) << ", "
            << "ErrorNo: " << pOrder->ErrorNo << ", "
            << "ExchangeRef: " << pOrder->ExchangeRef << ", "
            << "OrderSysID: " << pOrder->OrderSysID << ", "
            << "OrderStatus: " << pOrder->OrderStatus << ", "
            << "TradeVolume: " << pOrder->TradeVolume << ", "
            << "InsertTime: " << pOrder->InsertTime << ", "
            << "OrderLocalID: " << pOrder->OrderLocalID << ", "
            << "OrderGroupID: " << static_cast<int>(pOrder->OrderGroupID) << ", "
            << "GroupOrderRefControl: " << pOrder->GroupOrderRefControl << ", "
            << "OrderTriggerType: " << pOrder->OrderTriggerType << ", "
            << "ExchangeOrderAttribute: " << pOrder->ExchangeOrderAttribute << ", "
            << "UserRef: " << pOrder->UserRef << ", "
            << "InsertTimeStamp: " << pOrder->InsertTimeStamp << ", "
            << "LongOrderSysID: " << pOrder->LongOrderSysID << ", "
            << "CancelTimeStamp: " << pOrder->CancelTimeStamp << ", "
            << "SessionID: " << pOrder->SessionID;
        printf("%s\n", oss.str().c_str());
        last_order_sys_id = pOrder->LongOrderSysID;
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
