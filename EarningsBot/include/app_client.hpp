#pragma once

#include <memory>
#include <limits> // Required for std::numeric_limits

#include <EWrapper.h>
#include <EReaderOSSignal.h>
#include <EReader.h>
#include <OrderState.h>
#include <EClientSocket.h>
#include <fstream>
#include <ryml.hpp>


class AppClient : public EWrapper {

private:

    enum State {
        ST_CONNECT,
        ST_INITALIZE,
        ST_WAITING_FOR_PING,
        ST_TIME_UPDATED,
        ST_IDLE
    };

    //! connection
    const char* m_host {"127.0.0.1"};
    int m_port {7496};
    int m_clientID {8008135};
    static constexpr bool m_debug_print_connection_status {true};
    bool m_was_disconnected {false};

    //! timing
    time_t m_last_server_time {140701909750384}; //Max time_t
    static constexpr int m_ping_deadline {5};
    time_t m_start_of_idle_time {0};
    static constexpr int m_idle_time_before_ping {3};
    static constexpr bool m_debug_print_ping_times {true};

    //! socket_declare
    EReaderOSSignal m_osSignal;
    EClientSocket * m_pClient;

    //! state_declare
    State m_state {ST_CONNECT};
    static constexpr bool m_debug_print_stage_changes {false};

    //! reader_declare
    std::unique_ptr<EReader> m_pReader;

    //! order stuff?

    OrderId m_orderId {0};
    static constexpr bool m_extraAuth {false};

    //! visuals
    static constexpr bool m_visuals_enabled {true};

public:

    // Core
    AppClient() :
        m_osSignal(2000), //2-seconds timeout
        m_pClient(new EClientSocket(this, &m_osSignal)),
        m_last_server_time(140701909750384){};

    ~AppClient() {
        // destroy the reader before the client
        if( m_pReader )
            m_pReader.reset();

        delete m_pClient;
    }

    AppClient(const AppClient& a) = delete;
    AppClient& operator=(const AppClient& a) = delete;

    inline void change_state(State new_state){
        if constexpr (m_debug_print_stage_changes){
            std::cout << "\nChanged State: " << new_state;
        }
        m_state = new_state;
    }

    //Called directly from program
    inline void connect() {

        bool success = m_pClient->eConnect(m_host, m_port, m_clientID, m_extraAuth);

        if(success){
            m_pReader = std::unique_ptr<EReader>( new EReader(m_pClient, &m_osSignal) );
            m_pReader->start();

            change_state(ST_INITALIZE);
        }

    }

    inline void disconnect() {

        m_pClient->eDisconnect(true);

    };

    inline bool wasDisconnected(){
        return m_was_disconnected;
    }

    inline bool isConnected(){
        return m_pClient->isConnected();
    }

    inline void initialize() {

        auto config_path = std::filesystem::absolute("./config/config.yaml");
        std::ifstream file(config_path.c_str(), std::ios::binary | std::ios::ate);
        if (!file.is_open()) {
            // Handle error: file could not be opened
            throw std::runtime_error("Could not read yaml file to initialize program!");
        }

        std::streamsize size = file.tellg();
        file.seekg(0, std::ios::beg); // Seek back to the beginning

        char* buffer = new char[size + 1];
        file.read(buffer, size);
        buffer[size] = '\0'; // Null-terminate the string

        char yml_buf[] = "{foo: 1, bar: [2, 3], john: doe}";
        ryml::Tree tree = ryml::parse_in_place(yml_buf);

        std::cout << tree["foo"] << std::endl;

        change_state(ST_IDLE);

    }

    inline void update_visuals() {

    }

    inline void processMessages()
    {
        std::time_t now;

        switch (m_state) {

            case ST_INITALIZE:
                initialize();
                break;

            case ST_WAITING_FOR_PING:
                now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
                if(now - m_last_server_time > m_ping_deadline){
                    disconnect();
                    return;
                }
                break;
            case ST_TIME_UPDATED:
                m_start_of_idle_time = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
                change_state(ST_IDLE);
                break;

            case ST_IDLE:
                now = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
                if(now - m_start_of_idle_time > m_idle_time_before_ping){
                    if constexpr (m_visuals_enabled){
                        update_visuals();
                    }
                    m_pClient->reqCurrentTime();
                    change_state(ST_WAITING_FOR_PING);
                    m_last_server_time = 140701909750384;
                    return;
                }
                break;

            default:
                throw std::runtime_error("State was not set to something that makes sense! State: " + m_state);
        }

        m_osSignal.waitForSignal();
        errno = 0;
        m_pReader->processMsgs();
    }

    // Callbacks for Interactive Brokers

    void connectAck() override {
        if constexpr (m_debug_print_connection_status){
            std::cout << "API Connection Established.\n";
            std::cout << "Connection Status: " << m_pClient->isConnected() << "\n";
            std::cout << "Client ID: " << m_clientID << "\n";
        }
    }

    void connectionClosed() override {
        std::cerr << "API Connection Closed!\n" << std::flush;

        m_was_disconnected = true;

    }

    void currentTime( long time)
    {
        m_last_server_time = (time_t) time;
        change_state(ST_TIME_UPDATED);


        if constexpr (m_debug_print_ping_times) {
            struct tm timeinfo;
            char currentTime[80];

            #if defined(IB_WIN32)
            localtime_s(&timeinfo, &m_last_server_time);
            #else
            localtime_r(&t, &timeinfo);
            #endif
            strftime(currentTime, sizeof(currentTime), "%b %d, %Y %H:%M:%S", &timeinfo);
            printf("The server pinged back at time : %s\n", currentTime);
        }
    }





    void updateMktDepthL2(TickerId id, int position, const std::string &marketMaker, int operation, int side, double price,
                     Decimal size, bool isSmartDepth) override {};

    void tickByTickAllLast(int reqId, int tickType, time_t time, double price, Decimal size,
                           const TickAttribLast &tickAttribLast, const std::string &exchange,
                           const std::string &specialConditions) override {};

    void accountSummaryEnd(int reqId) override {};

    void error(int id, time_t errorTime, int errorCode, const std::string &errorString,
               const std::string &advancedOrderRejectJson) override {};

    void familyCodes(const std::vector<FamilyCode> &familyCodes) override {};

    void scannerParameters(const std::string &xml) override {};

    void tickPrice(TickerId tickerId, TickType field, double price, const TickAttrib &attrib) override {};

    void displayGroupList(int reqId, const std::string &groups) override {};

    void accountUpdateMultiEnd(int reqId) override {};

    void positionMultiEnd(int reqId) override {};

    void openOrderEnd() override {};

    void smartComponents(int reqId, const SmartComponentsMap &theMap) override {};

    void updatePortfolio(const Contract &contract, Decimal position, double marketPrice, double marketValue,
                         double averageCost, double unrealizedPNL, double realizedPNL,
                         const std::string &accountName) override {};

    void histogramData(int reqId, const HistogramDataVector &data) override {};

    void tickSize(TickerId tickerId, TickType field, Decimal size) override {};

    void tickNews(int tickerId, time_t timeStamp, const std::string &providerCode, const std::string &articleId,
                  const std::string &headline, const std::string &extraData) override {};

    void tickOptionComputation(TickerId tickerId, TickType tickType, int tickAttrib, double impliedVol, double delta,
                               double optPrice, double pvDividend, double gamma, double vega, double theta,
                               double undPrice) override {};

    void openOrdersEndProtoBuf(const protobuf::OpenOrdersEnd &openOrderEndProto) override {};

    void contractDetails(int reqId, const ContractDetails &contractDetails) override {};

    void historicalSchedule(int reqId, const std::string &startDateTime, const std::string &endDateTime,
                            const std::string &timeZone, const std::vector<HistoricalSession> &sessions) override {};

    void tickSnapshotEnd(int reqId) override {};

    void symbolSamples(int reqId, const std::vector<ContractDescription> &contractDescriptions) override {};

    void tickGeneric(TickerId tickerId, TickType tickType, double value) override {};

    void historicalTicks(int reqId, const std::vector<HistoricalTick> &ticks, bool done) override {};

    void currentTimeInMillis(time_t timeInMillis) override {};

    void historicalData(TickerId reqId, const Bar &bar) override {};

    void deltaNeutralValidation(int reqId, const DeltaNeutralContract &deltaNeutralContract) override {};

    void updateNewsBulletin(int msgId, int msgType, const std::string &newsMessage, const std::string &originExch) override {};

    void positionEnd() override {};

    void wshMetaData(int reqId, const std::string &dataJson) override {};

    void verifyMessageAPI(const std::string &apiData) override {};

    void verifyAndAuthCompleted(bool isSuccessful, const std::string &errorText) override {};

    void marketDataType(TickerId reqId, int marketDataType) override {};

    void tickByTickMidPoint(int reqId, time_t time, double midPoint) override {};

    void replaceFAEnd(int reqId, const std::string &text) override {};

    void fundamentalData(TickerId reqId, const std::string &data) override {};

    void verifyAndAuthMessageAPI(const std::string &apiData, const std::string &xyzChallange) override {};

    void commissionAndFeesReport(const CommissionAndFeesReport &commissionAndFeesReport) override {};

    void mktDepthExchanges(const std::vector<DepthMktDataDescription> &depthMktDataDescriptions) override {};

    void securityDefinitionOptionalParameter(int reqId, const std::string &exchange, int underlyingConId,
                                             const std::string &tradingClass, const std::string &multiplier,
                                             const std::set<std::string> &expirations,
                                             const std::set<double> &strikes) override {};

    void historicalDataEnd(int reqId, const std::string &startDateStr, const std::string &endDateStr) override {};

    void securityDefinitionOptionalParameterEnd(int reqId) override {};

    void tickReqParams(int tickerId, double minTick, const std::string &bboExchange, int snapshotPermissions) override {};

    void userInfo(int reqId, const std::string &whiteBrandingId) override {};

    void rerouteMktDepthReq(int reqId, int conid, const std::string &exchange) override {};

    void accountSummary(int reqId, const std::string &account, const std::string &tag, const std::string &value,
                        const std::string &currency) override {};

    void position(const std::string &account, const Contract &contract, Decimal position, double avgCost) override {};

    void execDetailsEnd(int reqId) override {};

    void execDetails(int reqId, const Contract &contract, const Execution &execution) override {};

    void nextValidId(OrderId orderId) override {};

    void updateMktDepth(TickerId id, int position, int operation, int side, double price, Decimal size) override {};

    void marketRule(int marketRuleId, const std::vector<PriceIncrement> &priceIncrements) override {};

    void receiveFA(faDataType pFaDataType, const std::string &cxml) override {};

    void completedOrdersEnd() override {};

    void historicalTicksBidAsk(int reqId, const std::vector<HistoricalTickBidAsk> &ticks, bool done) override {};

    void realtimeBar(TickerId reqId, long time, double open, double high, double low, double close, Decimal volume,
                     Decimal wap, int count) override {};

    void tickEFP(TickerId tickerId, TickType tickType, double basisPoints, const std::string &formattedBasisPoints,
                 double totalDividends, int holdDays, const std::string &futureLastTradeDate, double dividendImpact,
                 double dividendsToLastTradeDate) override {};

    void newsArticle(int requestId, int articleType, const std::string &articleText) override {};

    void orderBound(long long int permId, int clientId, int orderId) override {};

    void pnl(int reqId, double dailyPnL, double unrealizedPnL, double realizedPnL) override {};

    void historicalNewsEnd(int requestId, bool hasMore) override {};

    void managedAccounts(const std::string &accountsList) override {};

    void completedOrder(const Contract &contract, const Order &order, const OrderState &orderState) override {};

    void bondContractDetails(int reqId, const ContractDetails &contractDetails) override {};

    void displayGroupUpdated(int reqId, const std::string &contractInfo) override {};

    void scannerData(int reqId, int rank, const ContractDetails &contractDetails, const std::string &distance,
                     const std::string &benchmark, const std::string &projection, const std::string &legsStr) override {};

    void openOrder(OrderId orderId, const Contract &contract, const Order &order, const OrderState &state) override {};

    void execDetailsProtoBuf(const protobuf::ExecutionDetails &executionDetailsProto) override {};

    void updateAccountTime(const std::string &timeStamp) override {};

    void updateAccountValue(const std::string &key, const std::string &val, const std::string &currency,
                            const std::string &accountName) override {};

    void historicalTicksLast(int reqId, const std::vector<HistoricalTickLast> &ticks, bool done) override {};

    void winError(const std::string &str, int lastError) override {};

    void contractDetailsEnd(int reqId) override {};

    void openOrderProtoBuf(const protobuf::OpenOrder &openOrderProto) override {};

    void accountDownloadEnd(const std::string &accountName) override {};

    void historicalNews(int requestId, const std::string &time, const std::string &providerCode,
                        const std::string &articleId, const std::string &headline) override {};

    void orderStatusProtoBuf(const protobuf::OrderStatus &orderStatusProto) override {};

    void softDollarTiers(int reqId, const std::vector<SoftDollarTier> &tiers) override {};

    void orderStatus(OrderId orderId, const std::string &status, Decimal filled, Decimal remaining, double avgFillPrice,
                     long long int permId, int parentId, double lastFillPrice, int clientId, const std::string &whyHeld,
                     double mktCapPrice) override {};

    void tickByTickBidAsk(int reqId, time_t time, double bidPrice, double askPrice, Decimal bidSize, Decimal askSize,
                          const TickAttribBidAsk &tickAttribBidAsk) override {};

    void rerouteMktDataReq(int reqId, int conid, const std::string &exchange) override {};

    void positionMulti(int reqId, const std::string &account, const std::string &modelCode, const Contract &contract,
                       Decimal pos, double avgCost) override {};

    void scannerDataEnd(int reqId) override {};

    void headTimestamp(int reqId, const std::string &headTimestamp) override {};

    void historicalDataUpdate(TickerId reqId, const Bar &bar) override {};

    void verifyCompleted(bool isSuccessful, const std::string &errorText) override {};

    void pnlSingle(int reqId, Decimal pos, double dailyPnL, double unrealizedPnL, double realizedPnL, double value) override {};

    void errorProtoBuf(const protobuf::ErrorMessage &errorProto) override {};

    void wshEventData(int reqId, const std::string &dataJson) override {};

    void accountUpdateMulti(int reqId, const std::string &account, const std::string &modelCode, const std::string &key,
                            const std::string &value, const std::string &currency) override {};

    void tickString(TickerId tickerId, TickType tickType, const std::string &value) override {};

    void execDetailsEndProtoBuf(const protobuf::ExecutionDetailsEnd &executionDetailsEndProto) override {};

    void newsProviders(const std::vector<NewsProvider> &newsProviders) override {};


};