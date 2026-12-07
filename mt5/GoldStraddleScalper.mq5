//+------------------------------------------------------------------+
//|                                          GoldStraddleScalper.mq5 |
//|   Buy-Stop / Sell-Stop Straddle mit Trailing-Stop fuer XAUUSD    |
//|                                                                  |
//|   Nachbau des Bots aus den Videos (MT5, XAUUSD-ECN, M1):         |
//|   - ohne Position liegen genau 2 Pending-Orders im Markt:        |
//|       BUY STOP  = Ask + 0.60      SELL STOP = Bid - 0.60         |
//|     jede mit Stop-Loss 1.00 vom Einstieg, kein Take-Profit       |
//|   - wird eine Order ausgeloest, wird die andere geloescht        |
//|   - sobald der Trade mehr als 0.50 im Gewinn ist, folgt der      |
//|     Stop-Loss dem Kurs mit 0.50 Abstand (Trailing)               |
//|   - nach dem Schliessen wird sofort ein neues Paar gesetzt       |
//|                                                                  |
//|   Alle Abstaende sind PREISE (0.60 = 60 Cent beim Goldpreis),    |
//|   nicht Punkte - dadurch gleich bei 2- und 3-stelligen Brokern.  |
//+------------------------------------------------------------------+
#property copyright "GoldStraddleScalper"
#property version   "1.00"
#property description "Buy-Stop/Sell-Stop Straddle mit Trailing-Stop fuer XAUUSD (M1)."
#property description "Abstaende sind Preise: 0.60 = 60 Cent im Goldpreis."

//--- Lot-Modus
enum ENUM_GSS_LOT_MODE
  {
   GSS_LOT_FIXED = 0,   // Fester Lot
   GSS_LOT_RISK  = 1    // Risiko in % vom Kontostand
  };

input group "=== 1) Strategie (Werte 1:1 aus dem Video) ==="
input double InpEntryDistance        = 0.60;      // Abstand Buy-Stop/Sell-Stop zum Kurs (Preis)
input double InpStopLoss             = 1.00;      // Stop-Loss ab Einstieg (Preis)
input double InpTakeProfit           = 0.00;      // Take-Profit ab Einstieg (0 = aus, wie im Video)
input double InpTrailStart           = 0.50;      // Trailing beginnt, wenn Gewinn GROESSER als dieser Wert
input double InpTrailDistance        = 0.50;      // Trailing-Abstand hinter dem Kurs (Preis)
input double InpTrailStep            = 0.01;      // SL nur nachziehen, wenn er sich mind. so viel verbessert
input int    InpTrailMinIntervalMs   = 0;         // Mindestpause zwischen zwei SL-Aenderungen (ms, 0 = jeder Tick)

input group "=== 2) Lot ==="
input ENUM_GSS_LOT_MODE InpLotMode   = GSS_LOT_FIXED; // Lot-Modus
input double InpLots                 = 0.10;      // Fester Lot (Video: 0.10)
input double InpRiskPercent          = 1.00;      // Risiko pro Trade in % (nur im Risiko-Modus)

input group "=== 3) Schutzfilter ==="
input double InpMaxSpread            = 0.30;      // Max. Spread fuer neue Orders (Preis, 0 = aus)
input bool   InpCancelOnSpread       = true;      // Pending-Orders loeschen, solange Spread zu hoch
input int    InpNoTradeBeforeEndMin  = 10;        // Keine Orders X Min. vor Handelsschluss (0 = aus)
input int    InpNoTradeAfterStartMin = 10;        // Keine Orders X Min. nach Handelsstart (0 = aus)
input int    InpClosePosBeforeEndMin = 2;         // Position X Min. vor Handelsschluss schliessen (0 = aus)
input bool   InpUseTimeWindow        = false;     // Nur im Zeitfenster handeln (Serverzeit)
input string InpTimeStart            = "01:05";   // Zeitfenster Start (HH:MM)
input string InpTimeEnd              = "23:50";   // Zeitfenster Ende (HH:MM)
input int    InpMaxTickAgeSec        = 60;        // Keine neuen Orders, wenn letzter Kurs aelter (Sek., 0 = aus)

input group "=== 4) Risiko-Limits (0 = aus) ==="
input double InpDailyLossLimit       = 0.0;       // Max. Tagesverlust (Kontowaehrung)
input double InpDailyProfitTarget    = 0.0;       // Tagesziel Gewinn (Kontowaehrung)
input int    InpMaxTradesPerDay      = 0;         // Max. Trades pro Tag
input int    InpMaxConsecLosses      = 0;         // Pause nach X Verlusten in Folge
input int    InpCooldownMinutes      = 30;        // Dauer dieser Pause (Minuten)
input double InpMinEquity            = 0.0;       // Kein Handel unter diesem Equity
input int    InpMaxRequestsPerDay    = 0;         // Max. Server-Anfragen pro Tag (Prop-Firmen: z.B. 1800)

input group "=== 5) News-Pause (nur live, nicht im Strategietester) ==="
input bool   InpUseNewsFilter        = false;     // Bei wichtigen USD-News pausieren
input int    InpNewsMinutesBefore    = 5;         // Minuten vor der News
input int    InpNewsMinutesAfter     = 5;         // Minuten nach der News

input group "=== 6) Technik ==="
input long   InpMagic                = 20261207;  // Magic Number (eindeutig pro Chart)
input string InpComment              = "GSS";     // Order-Kommentar
input int    InpSlippagePoints       = 30;        // Max. Abweichung beim Markt-Schliessen (Punkte)
input bool   InpDeletePendingsOnRemove = true;    // Pending-Orders loeschen, wenn EA entfernt wird
input bool   InpShowPanel            = true;      // Status oben links im Chart anzeigen
input bool   InpVerboseLog           = false;     // Ausfuehrliches Log

//--- Trade-Server-Rueckgabecodes (numerisch, siehe MQL5-Doku "Trade Server Return Codes")
#define GSS_RC_REQUOTE          10004
#define GSS_RC_PLACED           10008
#define GSS_RC_DONE             10009
#define GSS_RC_DONE_PARTIAL     10010
#define GSS_RC_INVALID_PRICE    10015
#define GSS_RC_INVALID_STOPS    10016
#define GSS_RC_TRADE_DISABLED   10017
#define GSS_RC_MARKET_CLOSED    10018
#define GSS_RC_NO_MONEY         10019
#define GSS_RC_PRICE_CHANGED    10020
#define GSS_RC_PRICE_OFF        10021
#define GSS_RC_TOO_MANY         10024
#define GSS_RC_NO_CHANGES       10025
#define GSS_RC_SERVER_DISABLED  10026
#define GSS_RC_CLIENT_DISABLED  10027
#define GSS_RC_FROZEN           10029
#define GSS_RC_INVALID_FILL     10030
#define GSS_RC_LIMIT_ORDERS     10033
#define GSS_RC_LIMIT_VOLUME     10034
#define GSS_RC_POSITION_CLOSED  10036

#define GSS_MAX_POS_IDS         64
#define GSS_MAX_NEWS            64
#define GSS_WAIT_TIMEOUT_MS     10000

//--- Zustand eines Scans ueber eigene Orders/Positionen
struct SGssScan
  {
   int               buyStops;
   int               sellStops;
   ulong             buyStopTicket;
   ulong             sellStopTicket;
   int               positions;
  };

//--- globale Variablen
string   g_symbol        = "";
double   g_point         = 0.0;
int      g_digits        = 2;
bool     g_tester        = false;
bool     g_hedging       = true;
bool     g_ready         = false;     // Umgebung geprueft
bool     g_fatal         = false;     // dauerhaftes Problem, kein Handel
string   g_fatalText     = "";
string   g_status        = "Start";
string   g_blockReason   = "";
string   g_placeNote     = "";        // warum gerade kein Paar gesetzt werden kann (Lot/Margin/Limit)
string   g_placeNoteLogged = "";
string   g_lastLoggedBlock = "";

double   g_entryDist     = 0.0;
double   g_slDist        = 0.0;
double   g_tpDist        = 0.0;
double   g_trailStart    = 0.0;
double   g_trailDist     = 0.0;
double   g_trailStep     = 0.0;
double   g_learnedExtra  = 0.0;       // vom Broker erzwungener Zusatzabstand (gelernt)

ENUM_ORDER_TYPE_TIME    g_typeTime  = ORDER_TIME_GTC;
ENUM_ORDER_TYPE_FILLING g_pendFill  = ORDER_FILLING_RETURN;

ulong    g_lastTickMsc   = 0;
ulong    g_trkBuy        = 0;         // Ticket des eigenen Buy-Stops
ulong    g_trkSell       = 0;         // Ticket des eigenen Sell-Stops
ulong    g_waitSinceMs   = 0;         // seit wann auf Terminal-Zustand gewartet wird
ulong    g_nextPlaceMs   = 0;         // fruehester Zeitpunkt fuer neuen Order-Versuch
ulong    g_nextDeleteMs  = 0;
ulong    g_nextModifyMs  = 0;
ulong    g_nextCloseMs   = 0;
int      g_placeFails    = 0;
int      g_stopFails     = 0;
int      g_modFails      = 0;         // SL-Aenderungen in Folge fehlgeschlagen
int      g_trailStopFails= 0;
double   g_trailExtra    = 0.0;       // vom Broker erzwungener Zusatzabstand fuer das Trailing (gelernt)
ulong    g_spreadCalmMs  = 0;         // bis dahin nach Spread-Spitze keine neuen Orders
int      g_reqToday      = 0;         // gesendete Anfragen am aktuellen Server-Tag
datetime g_reqDay        = 0;
string   g_lastFailText  = "";
ulong    g_lastFailMs    = 0;

bool     g_statsDirty    = true;
datetime g_dayStart      = 0;
double   g_dayPL         = 0.0;
int      g_dayTrades     = 0;
int      g_consecLosses  = 0;
datetime g_lastCloseTime = 0;
ulong    g_lastStatsMs   = 0;

long     g_posIds[GSS_MAX_POS_IDS];
int      g_posIdCount    = 0;
int      g_posIdNext     = 0;

datetime g_newsTimes[GSS_MAX_NEWS];
int      g_newsCount     = 0;
datetime g_newsLoaded    = 0;

int      g_minStart      = 0;
int      g_minEnd        = 0;

//--- Prototypen
void     Manage();
void     UpdatePanel();
void     NoteStopFailure(const uint rc,const double spread,const bool priceStillValid);
bool     PositionClosedInHistory(const long posId);

//+------------------------------------------------------------------+
//| Hilfsfunktionen: Zeit, Preise, Texte                             |
//+------------------------------------------------------------------+
ulong NowMs()
  {
   if(g_tester)
      return(g_lastTickMsc);
   return(GetTickCount64());
  }

datetime ServerNow()
  {
   datetime t=TimeTradeServer();
   if(t<=0)
      t=TimeCurrent();
   return(t);
  }

double NormPrice(const double price)
  {
   double ts=SymbolInfoDouble(g_symbol,SYMBOL_TRADE_TICK_SIZE);
   if(ts>0.0)
      return(NormalizeDouble(MathRound(price/ts)*ts,g_digits));
   return(NormalizeDouble(price,g_digits));
  }

double FloorPrice(const double price)
  {
   double ts=SymbolInfoDouble(g_symbol,SYMBOL_TRADE_TICK_SIZE);
   if(ts<=0.0)
      ts=g_point;
   if(ts<=0.0)
      return(price);
   return(NormalizeDouble(MathFloor(price/ts+0.0000001)*ts,g_digits));
  }

double CeilPrice(const double price)
  {
   double ts=SymbolInfoDouble(g_symbol,SYMBOL_TRADE_TICK_SIZE);
   if(ts<=0.0)
      ts=g_point;
   if(ts<=0.0)
      return(price);
   return(NormalizeDouble(MathCeil(price/ts-0.0000001)*ts,g_digits));
  }

double StopsDist()
  {
   return((double)SymbolInfoInteger(g_symbol,SYMBOL_TRADE_STOPS_LEVEL)*g_point);
  }

double FreezeDist()
  {
   return((double)SymbolInfoInteger(g_symbol,SYMBOL_TRADE_FREEZE_LEVEL)*g_point);
  }

string PriceStr(const double price)
  {
   return(DoubleToString(price,g_digits));
  }

string TicketStr(const ulong ticket)
  {
   return(IntegerToString((long)ticket));
  }

string RetcodeText(const uint rc)
  {
   switch(rc)
     {
      case 10004: return("Requote");
      case 10006: return("Anfrage abgelehnt");
      case 10007: return("Vom Haendler abgebrochen");
      case 10008: return("Order platziert");
      case 10009: return("Ausgefuehrt");
      case 10010: return("Teilweise ausgefuehrt");
      case 10011: return("Verarbeitungsfehler");
      case 10012: return("Zeitueberschreitung");
      case 10013: return("Ungueltige Anfrage");
      case 10014: return("Ungueltiges Volumen");
      case 10015: return("Ungueltiger Preis");
      case 10016: return("Ungueltige Stops");
      case 10017: return("Handel deaktiviert");
      case 10018: return("Markt geschlossen");
      case 10019: return("Nicht genug Geld");
      case 10020: return("Preis geaendert");
      case 10021: return("Keine Kurse");
      case 10022: return("Ungueltiges Ablaufdatum");
      case 10023: return("Orderstatus geaendert");
      case 10024: return("Zu viele Anfragen");
      case 10025: return("Keine Aenderung");
      case 10026: return("Autotrading vom Server deaktiviert");
      case 10027: return("Autotrading im Terminal deaktiviert");
      case 10028: return("Anfrage gesperrt");
      case 10029: return("Order/Position eingefroren");
      case 10030: return("Fuellmodus nicht unterstuetzt");
      case 10031: return("Keine Verbindung");
      case 10032: return("Nur fuer Live-Konten");
      case 10033: return("Limit fuer Pending-Orders erreicht");
      case 10034: return("Volumen-Limit erreicht");
      case 10035: return("Ordertyp nicht erlaubt");
      case 10036: return("Position bereits geschlossen");
      default:    break;
     }
   return("Code "+IntegerToString((long)rc));
  }

void LogInfo(const string text)
  {
   Print("GSS: "+text);
  }

void LogDebug(const string text)
  {
   if(InpVerboseLog)
      Print("GSS[dbg]: "+text);
  }

int ParseHHMM(const string text,const int fallbackMinutes)
  {
   int pos=StringFind(text,":");
   if(pos<=0)
      return(fallbackMinutes);
   int h=(int)StringToInteger(StringSubstr(text,0,pos));
   int m=(int)StringToInteger(StringSubstr(text,pos+1));
   if(h<0 || h>24 || m<0 || m>59)
      return(fallbackMinutes);
   return(h*60+m);
  }

//+------------------------------------------------------------------+
//| Volumen                                                          |
//+------------------------------------------------------------------+
double NormVolume(const double lots)
  {
   double vmin=SymbolInfoDouble(g_symbol,SYMBOL_VOLUME_MIN);
   double vmax=SymbolInfoDouble(g_symbol,SYMBOL_VOLUME_MAX);
   double step=SymbolInfoDouble(g_symbol,SYMBOL_VOLUME_STEP);
   if(step<=0.0)
      step=(vmin>0.0 ? vmin : 0.01);
   double v=MathFloor(lots/step+0.0000001)*step;
   if(vmax>0.0 && v>vmax)
      v=vmax;
   if(v<vmin-0.0000001)
      return(0.0);
   return(NormalizeDouble(v,8));
  }

double CalcLots(const double slDist)
  {
   double lots=InpLots;
   if(InpLotMode==GSS_LOT_RISK)
     {
      double tickVal=SymbolInfoDouble(g_symbol,SYMBOL_TRADE_TICK_VALUE_LOSS);
      if(tickVal<=0.0)
         tickVal=SymbolInfoDouble(g_symbol,SYMBOL_TRADE_TICK_VALUE);
      double tickSize=SymbolInfoDouble(g_symbol,SYMBOL_TRADE_TICK_SIZE);
      double balance=AccountInfoDouble(ACCOUNT_BALANCE);
      double lossPerLot=0.0;
      if(tickVal>0.0 && tickSize>0.0)
         lossPerLot=slDist/tickSize*tickVal;
      if(lossPerLot>0.0 && InpRiskPercent>0.0)
         lots=balance*InpRiskPercent/100.0/lossPerLot;
      else
         lots=0.0;
     }
   return(NormVolume(lots));
  }

//+------------------------------------------------------------------+
//| Bekannte Positions-IDs (fuer die Tagesstatistik)                 |
//+------------------------------------------------------------------+
bool IsKnownPosId(const long posId)
  {
   if(posId==0)
      return(false);
   for(int i=0; i<g_posIdCount; i++)
      if(g_posIds[i]==posId)
         return(true);
   return(false);
  }

void RememberPosId(const long posId)
  {
   if(posId==0 || IsKnownPosId(posId))
      return;
   g_posIds[g_posIdNext]=posId;
   g_posIdNext=(g_posIdNext+1)%GSS_MAX_POS_IDS;
   if(g_posIdCount<GSS_MAX_POS_IDS)
      g_posIdCount++;
  }

//+------------------------------------------------------------------+
//| Tagesstatistik aus der Historie                                  |
//+------------------------------------------------------------------+
void RefreshDayStats()
  {
   datetime now=ServerNow();
   MqlDateTime dt;
   TimeToStruct(now,dt);
   dt.hour=0;
   dt.min=0;
   dt.sec=0;
   datetime dayStart=StructToTime(dt);
   g_dayStart=dayStart;
   g_statsDirty=false;
   g_lastStatsMs=NowMs();

   double   pl=0.0;
   int      trades=0;
   int      streak=0;
   datetime lastClose=0;

   if(!HistorySelect(dayStart,now+86400))
      return;
   int total=HistoryDealsTotal();
   for(int i=0; i<total; i++)
     {
      ulong deal=HistoryDealGetTicket(i);
      if(deal==0)
         continue;
      if(HistoryDealGetString(deal,DEAL_SYMBOL)!=g_symbol)
         continue;
      long entry=HistoryDealGetInteger(deal,DEAL_ENTRY);
      long magic=HistoryDealGetInteger(deal,DEAL_MAGIC);
      long posId=HistoryDealGetInteger(deal,DEAL_POSITION_ID);
      bool ours=(magic==InpMagic);
      if(ours && entry==DEAL_ENTRY_IN)
         RememberPosId(posId);
      if(!ours)
         ours=IsKnownPosId(posId);
      if(!ours)
         continue;
      double result=HistoryDealGetDouble(deal,DEAL_PROFIT)
                    +HistoryDealGetDouble(deal,DEAL_SWAP)
                    +HistoryDealGetDouble(deal,DEAL_COMMISSION);
      pl+=result;
      if(entry==DEAL_ENTRY_OUT || entry==DEAL_ENTRY_OUT_BY || entry==DEAL_ENTRY_INOUT)
        {
         trades++;
         if(result<0.0)
            streak++;
         else
            streak=0;
         lastClose=(datetime)HistoryDealGetInteger(deal,DEAL_TIME);
        }
     }
   g_dayPL=pl;
   g_dayTrades=trades;
   g_consecLosses=streak;
   g_lastCloseTime=lastClose;
  }

//+------------------------------------------------------------------+
//| Handelssession: Sekunden seit Start / bis Ende                   |
//+------------------------------------------------------------------+
bool SessionWindow(const datetime now,int &sinceStart,int &toEnd)
  {
   sinceStart=1000000;
   toEnd=1000000;
   MqlDateTime dt;
   TimeToStruct(now,dt);
   int sod=dt.hour*3600+dt.min*60+dt.sec;
   ENUM_DAY_OF_WEEK dow=(ENUM_DAY_OF_WEEK)dt.day_of_week;
   datetime from=0;
   datetime to=0;
//--- keine Session-Daten vorhanden -> nicht einschraenken
   bool anyInfo=false;
   for(int d=0; d<7 && !anyInfo; d++)
      if(SymbolInfoSessionTrade(g_symbol,(ENUM_DAY_OF_WEEK)d,0,from,to))
         anyInfo=true;
   if(!anyInfo)
      return(true);

   for(uint i=0; i<16; i++)
     {
      if(!SymbolInfoSessionTrade(g_symbol,dow,i,from,to))
         break;
      int f=(int)from;
      int t=(int)to;
      if(t<=f)
         continue;
      if(sod<f || sod>=t)
         continue;
      sinceStart=sod-f;
      toEnd=t-sod;
      //--- Session laeuft ueber Mitternacht weiter?
      if(t>=86400)
        {
         ENUM_DAY_OF_WEEK nextDay=(ENUM_DAY_OF_WEEK)((dt.day_of_week+1)%7);
         datetime nf=0;
         datetime nt=0;
         for(uint k=0; k<16; k++)
           {
            if(!SymbolInfoSessionTrade(g_symbol,nextDay,k,nf,nt))
               break;
            if((int)nf==0 && (int)nt>0)
              {
               toEnd+=(int)nt;
               break;
              }
           }
        }
      //--- Session begann schon am Vortag?
      if(f==0)
        {
         ENUM_DAY_OF_WEEK prevDay=(ENUM_DAY_OF_WEEK)((dt.day_of_week+6)%7);
         datetime pf=0;
         datetime pt=0;
         for(uint k=0; k<16; k++)
           {
            if(!SymbolInfoSessionTrade(g_symbol,prevDay,k,pf,pt))
               break;
            if((int)pt>=86400 && (int)pt>(int)pf)
              {
               sinceStart+=(int)pt-(int)pf;
               break;
              }
           }
        }
      return(true);
     }
   return(false);
  }

bool InTimeWindow(const datetime now)
  {
   MqlDateTime dt;
   TimeToStruct(now,dt);
   int m=dt.hour*60+dt.min;
   if(g_minStart==g_minEnd)
      return(true);
   if(g_minStart<g_minEnd)
      return(m>=g_minStart && m<g_minEnd);
   return(m>=g_minStart || m<g_minEnd);
  }

//+------------------------------------------------------------------+
//| News (MQL5-Wirtschaftskalender, nur live)                        |
//+------------------------------------------------------------------+
void LoadNews(const datetime now)
  {
   g_newsLoaded=now;
   g_newsCount=0;
   if(g_tester)
      return;
   MqlCalendarValue values[];
   int n=CalendarValueHistory(values,now-3600,now+86400,NULL,"USD");
   if(n<=0)
      return;
   for(int i=0; i<n && g_newsCount<GSS_MAX_NEWS; i++)
     {
      MqlCalendarEvent ev;
      if(!CalendarEventById(values[i].event_id,ev))
         continue;
      if(ev.importance!=CALENDAR_IMPORTANCE_HIGH)
         continue;
      g_newsTimes[g_newsCount]=values[i].time;
      g_newsCount++;
     }
  }

bool NewsBlock(const datetime now)
  {
   if(!InpUseNewsFilter || g_tester)
      return(false);
   if(g_newsLoaded==0 || now-g_newsLoaded>1800 || now<g_newsLoaded)
      LoadNews(now);
   for(int i=0; i<g_newsCount; i++)
     {
      datetime t=g_newsTimes[i];
      if(now>=t-InpNewsMinutesBefore*60 && now<=t+InpNewsMinutesAfter*60)
         return(true);
     }
   return(false);
  }

//+------------------------------------------------------------------+
//| Darf der EA ueberhaupt Anfragen senden?                          |
//+------------------------------------------------------------------+
bool TradePermitted(string &why)
  {
   if(g_tester)
      return(true);
   if(TerminalInfoInteger(TERMINAL_TRADE_ALLOWED)==0)
     {
      why="Algo-Trading im Terminal ist AUS (Button oben)";
      return(false);
     }
   if(MQLInfoInteger(MQL_TRADE_ALLOWED)==0)
     {
      why="Algo-Trading fuer diesen EA nicht erlaubt (EA-Eigenschaften)";
      return(false);
     }
   if(AccountInfoInteger(ACCOUNT_TRADE_EXPERT)==0)
     {
      why="Broker erlaubt keinen EA-Handel auf diesem Konto";
      return(false);
     }
   if(AccountInfoInteger(ACCOUNT_TRADE_ALLOWED)==0)
     {
      why="Handel fuer dieses Konto gesperrt (Investor-Login?)";
      return(false);
     }
   return(true);
  }

//+------------------------------------------------------------------+
//| Duerfen NEUE Pending-Orders gesetzt werden?                      |
//| cancelPendings: bei diesem Grund bestehende Orders loeschen      |
//+------------------------------------------------------------------+
bool EntryAllowed(const MqlTick &tick,const datetime now,string &why,bool &cancelPendings)
  {
   cancelPendings=true;
   long mode=SymbolInfoInteger(g_symbol,SYMBOL_TRADE_MODE);
   if(mode!=SYMBOL_TRADE_MODE_FULL)
     {
      why="Symbol nicht voll handelbar (nur Schliessen/einseitig)";
      return(false);
     }
   int sinceStart=0;
   int toEnd=0;
   if(!SessionWindow(now,sinceStart,toEnd))
     {
      why="Markt geschlossen";
      cancelPendings=false;
      return(false);
     }
   if(InpNoTradeBeforeEndMin>0 && toEnd<=InpNoTradeBeforeEndMin*60)
     {
      why="Pause vor Handelsschluss";
      return(false);
     }
   if(InpNoTradeAfterStartMin>0 && sinceStart<InpNoTradeAfterStartMin*60)
     {
      why="Pause nach Handelsstart";
      return(false);
     }
   if(InpUseTimeWindow && !InTimeWindow(now))
     {
      why="Ausserhalb des Zeitfensters";
      return(false);
     }
   if(InpMinEquity>0.0 && AccountInfoDouble(ACCOUNT_EQUITY)<InpMinEquity)
     {
      why="Equity unter Minimum";
      return(false);
     }
   if(InpDailyLossLimit>0.0 && g_dayPL<=-InpDailyLossLimit)
     {
      why="Tagesverlust-Limit erreicht";
      return(false);
     }
   if(InpDailyProfitTarget>0.0 && g_dayPL>=InpDailyProfitTarget)
     {
      why="Tagesziel erreicht";
      return(false);
     }
   if(InpMaxTradesPerDay>0 && g_dayTrades>=InpMaxTradesPerDay)
     {
      why="Max. Trades pro Tag erreicht";
      return(false);
     }
   if(InpMaxConsecLosses>0 && g_consecLosses>=InpMaxConsecLosses && g_lastCloseTime>0
      && now-g_lastCloseTime<InpCooldownMinutes*60)
     {
      why="Pause nach Verlustserie";
      return(false);
     }
   if(InpMaxRequestsPerDay>0 && g_reqToday>=InpMaxRequestsPerDay)
     {
      why="Tageslimit fuer Server-Anfragen erreicht";
      return(false);
     }
   if(NewsBlock(now))
     {
      why="News-Pause";
      return(false);
     }
   if(InpMaxTickAgeSec>0 && now-tick.time>InpMaxTickAgeSec)
     {
      why="Keine frischen Kurse";
      cancelPendings=false;
      return(false);
     }
   double spread=tick.ask-tick.bid;
   if(InpMaxSpread>0.0 && spread>InpMaxSpread+g_point*0.5)
     {
      //--- nach einer Spread-Spitze 5 s Ruhe abwarten (verhindert Setzen/Loeschen im Sekundentakt)
      g_spreadCalmMs=NowMs()+5000;
      why="Spread zu hoch";
      cancelPendings=InpCancelOnSpread;
      return(false);
     }
   if(g_spreadCalmMs!=0)
     {
      if(NowMs()<g_spreadCalmMs)
        {
         why="Spread zu hoch";
         cancelPendings=InpCancelOnSpread;
         return(false);
        }
      g_spreadCalmMs=0;
     }
   return(true);
  }

//+------------------------------------------------------------------+
//| Scan: eigene Pending-Orders und Positionen zaehlen               |
//+------------------------------------------------------------------+
void ScanState(SGssScan &st)
  {
   st.buyStops=0;
   st.sellStops=0;
   st.buyStopTicket=0;
   st.sellStopTicket=0;
   st.positions=0;

   int total=OrdersTotal();
   for(int i=total-1; i>=0; i--)
     {
      ulong ticket=OrderGetTicket(i);
      if(ticket==0)
         continue;
      if(OrderGetString(ORDER_SYMBOL)!=g_symbol)
         continue;
      if(OrderGetInteger(ORDER_MAGIC)!=InpMagic)
         continue;
      long type=OrderGetInteger(ORDER_TYPE);
      if(type==ORDER_TYPE_BUY_STOP)
        {
         st.buyStops++;
         if(st.buyStopTicket==0 || ticket==g_trkBuy)
            st.buyStopTicket=ticket;
        }
      else
         if(type==ORDER_TYPE_SELL_STOP)
           {
            st.sellStops++;
            if(st.sellStopTicket==0 || ticket==g_trkSell)
               st.sellStopTicket=ticket;
           }
     }

   int ptotal=PositionsTotal();
   for(int i=ptotal-1; i>=0; i--)
     {
      ulong ticket=PositionGetTicket(i);
      if(ticket==0)
         continue;
      if(PositionGetString(POSITION_SYMBOL)!=g_symbol)
         continue;
      if(PositionGetInteger(POSITION_MAGIC)!=InpMagic)
         continue;
      st.positions++;
      RememberPosId(PositionGetInteger(POSITION_IDENTIFIER));
     }
  }

//+------------------------------------------------------------------+
//| Anfrage senden, Ergebnis auswerten                               |
//+------------------------------------------------------------------+
bool SendRequest(MqlTradeRequest &req,MqlTradeResult &res,const string what)
  {
   ZeroMemory(res);
   ResetLastError();
   g_reqToday++;
   bool sent=OrderSend(req,res);
   uint rc=res.retcode;
   if(sent && (rc==GSS_RC_DONE || rc==GSS_RC_PLACED || rc==GSS_RC_DONE_PARTIAL))
     {
      LogDebug(what+" ok");
      return(true);
     }
   if(rc==GSS_RC_NO_CHANGES)
      return(true);
//--- gleiche Fehlermeldung hoechstens alle 5 s ins Log schreiben
   string failText=IntegerToString((long)req.action)+"/"+IntegerToString((long)rc);
   ulong  nowMs=NowMs();
   if(failText!=g_lastFailText || nowMs-g_lastFailMs>=5000 || InpVerboseLog)
     {
      g_lastFailText=failText;
      g_lastFailMs=nowMs;
      LogInfo(what+" fehlgeschlagen: "+RetcodeText(rc)+" (retcode "+IntegerToString((long)rc)
              +", Fehler "+IntegerToString((long)GetLastError())+")");
     }
   return(false);
  }

//+------------------------------------------------------------------+
//| Wartezeit nach Fehlern (waechst mit jedem Fehlversuch)           |
//+------------------------------------------------------------------+
void PlaceBackoff(const uint rc)
  {
   g_placeFails++;
   ulong delay=500;
   int shift=g_placeFails-1;
   if(shift>6)
      shift=6;
   for(int i=0; i<shift; i++)
      delay*=2;
   if(delay>30000)
      delay=30000;
   if(rc==GSS_RC_NO_MONEY || rc==GSS_RC_LIMIT_ORDERS || rc==GSS_RC_LIMIT_VOLUME)
      delay=60000;
   if(rc==GSS_RC_MARKET_CLOSED || rc==GSS_RC_TRADE_DISABLED || rc==GSS_RC_SERVER_DISABLED
      || rc==GSS_RC_CLIENT_DISABLED)
      delay=30000;
   if(rc==GSS_RC_TOO_MANY && delay<5000)
      delay=5000;
   g_nextPlaceMs=NowMs()+delay;
  }

//+------------------------------------------------------------------+
//| Pending-Order loeschen                                           |
//+------------------------------------------------------------------+
bool RemoveOrder(const ulong ticket,const string reason)
  {
   MqlTradeRequest req;
   MqlTradeResult  res;
   ZeroMemory(req);
   ZeroMemory(res);
   req.action=TRADE_ACTION_REMOVE;
   req.order=ticket;
   bool ok=SendRequest(req,res,"Loeschen #"+TicketStr(ticket)+" ("+reason+")");
   if(ok)
     {
      if(ticket==g_trkBuy)
         g_trkBuy=0;
      if(ticket==g_trkSell)
         g_trkSell=0;
     }
   return(ok);
  }

//--- liegt die Stop-Order so nah am Kurs, dass der Broker sie eingefroren hat?
bool PendingFrozen(const long type,const double price)
  {
   double freeze=FreezeDist();
   if(freeze<=0.0)
      return(false);
   MqlTick t;
   if(!SymbolInfoTick(g_symbol,t))
      return(false);
   if(type==ORDER_TYPE_BUY_STOP)
      return(price-t.ask<=freeze+g_point*0.5);
   return(t.bid-price<=freeze+g_point*0.5);
  }

//--- alle eigenen Pending-Orders loeschen; true = keine mehr uebrig
bool RemoveAllPendings(const string reason)
  {
   ulong nowMs=NowMs();
   if(nowMs<g_nextDeleteMs)
      return(false);
   bool allGone=true;
   int total=OrdersTotal();
   for(int i=total-1; i>=0; i--)
     {
      ulong ticket=OrderGetTicket(i);
      if(ticket==0)
         continue;
      if(OrderGetString(ORDER_SYMBOL)!=g_symbol)
         continue;
      if(OrderGetInteger(ORDER_MAGIC)!=InpMagic)
         continue;
      long type=OrderGetInteger(ORDER_TYPE);
      if(type!=ORDER_TYPE_BUY_STOP && type!=ORDER_TYPE_SELL_STOP)
         continue;
      //--- innerhalb des Freeze-Levels lehnt der Server das Loeschen ab: spaeter erneut
      if(PendingFrozen(type,OrderGetDouble(ORDER_PRICE_OPEN)))
        {
         allGone=false;
         continue;
        }
      if(!RemoveOrder(ticket,reason))
         allGone=false;
     }
   if(!allGone)
      g_nextDeleteMs=nowMs+300;
   return(allGone);
  }

//--- ueberzaehlige Orders einer Seite loeschen (es darf nur je 1 geben)
void RemoveDuplicates(const SGssScan &st)
  {
   ulong nowMs=NowMs();
   if(nowMs<g_nextDeleteMs)
      return;
   int total=OrdersTotal();
   for(int i=total-1; i>=0; i--)
     {
      ulong ticket=OrderGetTicket(i);
      if(ticket==0)
         continue;
      if(OrderGetString(ORDER_SYMBOL)!=g_symbol)
         continue;
      if(OrderGetInteger(ORDER_MAGIC)!=InpMagic)
         continue;
      long type=OrderGetInteger(ORDER_TYPE);
      bool extra=false;
      if(type==ORDER_TYPE_BUY_STOP && st.buyStops>1 && ticket!=st.buyStopTicket)
         extra=true;
      if(type==ORDER_TYPE_SELL_STOP && st.sellStops>1 && ticket!=st.sellStopTicket)
         extra=true;
      if(!extra)
         continue;
      if(!RemoveOrder(ticket,"doppelte Order"))
         g_nextDeleteMs=nowMs+300;
     }
  }

//+------------------------------------------------------------------+
//| Eine Stop-Order senden                                           |
//+------------------------------------------------------------------+
bool SendPending(const ENUM_ORDER_TYPE type,const double price,const double sl,const double tp,
                 const double lots,ulong &ticket,uint &retcode)
  {
   MqlTradeRequest req;
   MqlTradeResult  res;
   ZeroMemory(req);
   ZeroMemory(res);
   req.action=TRADE_ACTION_PENDING;
   req.symbol=g_symbol;
   req.magic=(ulong)InpMagic;
   req.volume=lots;
   req.type=type;
   req.price=price;
   req.sl=sl;
   req.tp=tp;
   req.type_filling=g_pendFill;
   req.type_time=g_typeTime;
   req.expiration=0;
   req.comment=InpComment;
   string what=(type==ORDER_TYPE_BUY_STOP ? "BUY STOP " : "SELL STOP ")+DoubleToString(lots,2)
               +" @ "+PriceStr(price)+" SL "+PriceStr(sl);
   bool ok=SendRequest(req,res,what);
   retcode=res.retcode;
   ticket=res.order;
   if(!ok && retcode==GSS_RC_INVALID_FILL)
     {
      //--- Broker lehnt den Fuellmodus ab: naechsten probieren
      if(g_pendFill==ORDER_FILLING_RETURN)
         g_pendFill=ORDER_FILLING_IOC;
      else
         if(g_pendFill==ORDER_FILLING_IOC)
            g_pendFill=ORDER_FILLING_FOK;
         else
            g_pendFill=ORDER_FILLING_RETURN;
     }
   return(ok && ticket!=0);
  }

//--- waere die Stop-Order mit diesem Preis beim aktuellen Kurs noch zulaessig?
bool PendingStillValid(const ENUM_ORDER_TYPE type,const double price,const double minStop)
  {
   MqlTick t;
   if(!SymbolInfoTick(g_symbol,t))
      return(false);
   if(type==ORDER_TYPE_BUY_STOP)
      return(price-t.ask>=minStop+g_point*0.5);
   return(t.bid-price>=minStop+g_point*0.5);
  }

//+------------------------------------------------------------------+
//| Neues Paar BUY STOP + SELL STOP setzen                           |
//+------------------------------------------------------------------+
void PlacePair(const MqlTick &tick)
  {
   double point=g_point;
   double minStop=StopsDist();
   double spread=tick.ask-tick.bid;

   double dist=g_entryDist+g_learnedExtra;
   if(minStop>0.0 && dist<minStop+point)
      dist=minStop+point;
   double slDist=g_slDist;
   if(minStop>0.0 && slDist<minStop+point)
      slDist=minStop+point;
   double tpDist=g_tpDist;
   if(tpDist>0.0 && minStop>0.0 && tpDist<minStop+point)
      tpDist=minStop+point;

   double buyPrice=NormPrice(tick.ask+dist);
   double sellPrice=NormPrice(tick.bid-dist);
   double buySL=NormPrice(buyPrice-slDist);
   double sellSL=NormPrice(sellPrice+slDist);
   double buyTP=(tpDist>0.0 ? NormPrice(buyPrice+tpDist) : 0.0);
   double sellTP=(tpDist>0.0 ? NormPrice(sellPrice-tpDist) : 0.0);

   double lots=CalcLots(slDist);
   if(lots<=0.0)
     {
      g_placeNote="Lot zu klein fuer dieses Symbol/Konto";
      g_nextPlaceMs=NowMs()+60000;
      return;
     }

//--- Limit fuer Anzahl Pending-Orders
   long limitOrders=AccountInfoInteger(ACCOUNT_LIMIT_ORDERS);
   if(limitOrders>0 && OrdersTotal()+2>(int)limitOrders)
     {
      g_placeNote="Broker-Limit fuer Pending-Orders erreicht";
      g_nextPlaceMs=NowMs()+60000;
      return;
     }

//--- Margin fuer eine Seite muss frei sein
   double margin=0.0;
   if(OrderCalcMargin(ORDER_TYPE_BUY,g_symbol,lots,tick.ask,margin))
     {
      if(margin>0.0 && AccountInfoDouble(ACCOUNT_MARGIN_FREE)<margin*1.2)
        {
         g_placeNote="Zu wenig freie Margin";
         g_nextPlaceMs=NowMs()+60000;
         return;
        }
     }

   ulong tb=0;
   ulong ts=0;
   uint  rc=0;
   if(!SendPending(ORDER_TYPE_BUY_STOP,buyPrice,buySL,buyTP,lots,tb,rc))
     {
      if(tb!=0)
         RemoveOrder(tb,"Paar unvollstaendig");
      NoteStopFailure(rc,spread,PendingStillValid(ORDER_TYPE_BUY_STOP,buyPrice,minStop));
      PlaceBackoff(rc);
      return;
     }
   g_trkBuy=tb;
   g_waitSinceMs=0;

//--- Kurs kann sich waehrend der ersten Anfrage bewegt haben: Sell-Preis noch gueltig?
   MqlTick now;
   bool sellValid=true;
   if(SymbolInfoTick(g_symbol,now))
     {
      if(now.bid-sellPrice<minStop+point*0.5)
         sellValid=false;
     }
   if(!sellValid || !SendPending(ORDER_TYPE_SELL_STOP,sellPrice,sellSL,sellTP,lots,ts,rc))
     {
      if(!sellValid)
         rc=GSS_RC_PRICE_CHANGED;
      //--- nie ein halbes Paar liegen lassen
      if(ts!=0)
         RemoveOrder(ts,"Paar unvollstaendig");
      RemoveOrder(tb,"Paar unvollstaendig");
      NoteStopFailure(rc,spread,PendingStillValid(ORDER_TYPE_SELL_STOP,sellPrice,minStop));
      PlaceBackoff(rc);
      return;
     }
   g_trkSell=ts;
   g_placeFails=0;
   g_stopFails=0;
   g_nextPlaceMs=0;
   LogInfo("Neues Paar: BUY STOP "+PriceStr(buyPrice)+" (SL "+PriceStr(buySL)+")  SELL STOP "
           +PriceStr(sellPrice)+" (SL "+PriceStr(sellSL)+")  Lot "+DoubleToString(lots,2));
  }

//--- merkt sich wiederholte "ungueltige Stops/Preis"-Ablehnungen und vergroessert den Abstand.
//--- Zaehlt nur, wenn die Order beim aktuellen Kurs eigentlich gueltig waere - sonst war
//--- einfach der Kurs schneller als die Anfrage.
void NoteStopFailure(const uint rc,const double spread,const bool priceStillValid)
  {
   if((rc!=GSS_RC_INVALID_STOPS && rc!=GSS_RC_INVALID_PRICE) || !priceStillValid)
     {
      g_stopFails=0;
      return;
     }
   g_stopFails++;
   if(g_stopFails<3)
      return;
   g_stopFails=0;
   double add=spread;
   if(add<5.0*g_point)
      add=5.0*g_point;
   if(g_learnedExtra+add<=1.0+g_point*0.5)
     {
      g_learnedExtra+=add;
      LogInfo("Broker lehnt den Abstand ab - Abstand wird um "+PriceStr(g_learnedExtra)+" vergroessert");
     }
  }

//+------------------------------------------------------------------+
//| SL/TP einer Position aendern                                     |
//+------------------------------------------------------------------+
bool ModifySL(const ulong ticket,const double sl,const double tp,uint &retcode)
  {
   MqlTradeRequest req;
   MqlTradeResult  res;
   ZeroMemory(req);
   ZeroMemory(res);
   req.action=TRADE_ACTION_SLTP;
   req.symbol=g_symbol;
   req.position=ticket;
   req.magic=(ulong)InpMagic;
   req.sl=sl;
   req.tp=tp;
   bool ok=SendRequest(req,res,"SL #"+TicketStr(ticket)+" -> "+PriceStr(sl));
   retcode=res.retcode;
   return(ok);
  }

//+------------------------------------------------------------------+
//| Wartezeit nach einer fehlgeschlagenen SL-Aenderung               |
//+------------------------------------------------------------------+
void ModifyBackoff(const uint rc,const double spread)
  {
   ulong nowMs=NowMs();
   ulong delay=300;
   g_modFails++;
   if(rc==GSS_RC_TOO_MANY)
     {
      //--- Server meldet "zu viele Anfragen": 1, 2, 4, 8, 16, 30 Sekunden
      delay=1000;
      int shift=g_modFails-1;
      if(shift>5)
         shift=5;
      for(int i=0; i<shift; i++)
         delay*=2;
      if(delay>30000)
         delay=30000;
     }
   else
      if(g_modFails>10)
         delay=2000;
   if(rc==GSS_RC_INVALID_STOPS)
     {
      //--- Broker verlangt offenbar mehr Abstand als gemeldet: Trailing-Abstand vergroessern
      g_trailStopFails++;
      if(g_trailStopFails>=3)
        {
         g_trailStopFails=0;
         double add=spread;
         if(add<5.0*g_point)
            add=5.0*g_point;
         if(g_trailExtra+add<=1.0+g_point*0.5)
           {
            g_trailExtra+=add;
            LogInfo("Broker lehnt den Trailing-Abstand ab - Abstand wird um "+PriceStr(g_trailExtra)
                    +" vergroessert");
           }
        }
     }
   g_nextModifyMs=nowMs+delay;
  }

//--- SL-Aenderung senden und Erfolg/Fehler verbuchen
void TrySetSL(const ulong ticket,const double sl,const double tp,const double spread)
  {
   uint rc=0;
   if(ModifySL(ticket,sl,tp,rc))
     {
      g_modFails=0;
      g_trailStopFails=0;
      if(InpTrailMinIntervalMs>0)
         g_nextModifyMs=NowMs()+(ulong)InpTrailMinIntervalMs;
      return;
     }
   if(rc==GSS_RC_POSITION_CLOSED)
      return;
   ModifyBackoff(rc,spread);
  }

//+------------------------------------------------------------------+
//| Position am Markt schliessen                                     |
//+------------------------------------------------------------------+
bool ClosePositionMarket(const ulong ticket,const string reason)
  {
   if(!PositionSelectByTicket(ticket))
      return(false);
   long   type=PositionGetInteger(POSITION_TYPE);
   double volume=PositionGetDouble(POSITION_VOLUME);
   MqlTick tick;
   if(!SymbolInfoTick(g_symbol,tick))
      return(false);
   MqlTradeRequest req;
   MqlTradeResult  res;
   ZeroMemory(req);
   ZeroMemory(res);
   req.action=TRADE_ACTION_DEAL;
   req.symbol=g_symbol;
   req.position=ticket;
   req.magic=(ulong)InpMagic;
   req.volume=volume;
   req.deviation=(ulong)(InpSlippagePoints>0 ? InpSlippagePoints : 0);
   req.comment=InpComment;
   if(type==POSITION_TYPE_BUY)
     {
      req.type=ORDER_TYPE_SELL;
      req.price=tick.bid;
     }
   else
     {
      req.type=ORDER_TYPE_BUY;
      req.price=tick.ask;
     }
   long fillMode=SymbolInfoInteger(g_symbol,SYMBOL_FILLING_MODE);
   if((fillMode&SYMBOL_FILLING_FOK)!=0)
      req.type_filling=ORDER_FILLING_FOK;
   else
      if((fillMode&SYMBOL_FILLING_IOC)!=0)
         req.type_filling=ORDER_FILLING_IOC;
      else
         req.type_filling=ORDER_FILLING_RETURN;
   return(SendRequest(req,res,"Schliessen #"+TicketStr(ticket)+" ("+reason+")"));
  }

//+------------------------------------------------------------------+
//| Offene Positionen: SL sicherstellen, Trailing, Schluss vor Ende  |
//+------------------------------------------------------------------+
void ManagePositions(const MqlTick &tick,const datetime now)
  {
   ulong  nowMs=NowMs();
   double point=g_point;
   double minStop=StopsDist();
   double freeze=FreezeDist();
   double eps=point*0.5;
   double spread=tick.ask-tick.bid;
//--- ein neuer SL muss ausserhalb von Stops-Level UND Freeze-Level liegen
   double minDist=(minStop>freeze ? minStop : freeze);
   double trailDist=g_trailDist+g_trailExtra;

   bool closeForSession=false;
   if(InpClosePosBeforeEndMin>0)
     {
      int sinceStart=0;
      int toEnd=0;
      if(SessionWindow(now,sinceStart,toEnd) && toEnd<=InpClosePosBeforeEndMin*60)
         closeForSession=true;
     }

   int total=PositionsTotal();
   for(int i=total-1; i>=0; i--)
     {
      ulong ticket=PositionGetTicket(i);
      if(ticket==0)
         continue;
      if(PositionGetString(POSITION_SYMBOL)!=g_symbol)
         continue;
      if(PositionGetInteger(POSITION_MAGIC)!=InpMagic)
         continue;
      long   type=PositionGetInteger(POSITION_TYPE);
      double open=PositionGetDouble(POSITION_PRICE_OPEN);
      double sl=PositionGetDouble(POSITION_SL);
      double tp=PositionGetDouble(POSITION_TP);

      if(closeForSession)
        {
         if(nowMs>=g_nextCloseMs)
           {
            if(!ClosePositionMarket(ticket,"vor Handelsschluss"))
               g_nextCloseMs=nowMs+1000;
           }
         continue;
        }

      if(type==POSITION_TYPE_BUY)
        {
         //--- Position ohne SL (Broker hat ihn verworfen): sofort nachtragen
         if(sl<=0.0)
           {
            double want=NormPrice(open-g_slDist);
            if(tick.bid-want<minStop+eps)
              {
               if(nowMs>=g_nextCloseMs && !ClosePositionMarket(ticket,"kein SL moeglich"))
                  g_nextCloseMs=nowMs+1000;
              }
            else
               if(nowMs>=g_nextModifyMs)
                  TrySetSL(ticket,want,tp,spread);
            continue;
           }
         double profit=tick.bid-open;
         if(profit<=g_trailStart+eps)
            continue;
         double newSL=NormPrice(tick.bid-trailDist);
         if(minDist>0.0 && tick.bid-newSL<minDist-eps)
            newSL=FloorPrice(tick.bid-minDist);
         if(newSL<sl+g_trailStep-eps)
            continue;
         if(freeze>0.0 && tick.bid-sl<=freeze+eps)
            continue;
         if(nowMs<g_nextModifyMs)
            continue;
         TrySetSL(ticket,newSL,tp,spread);
        }
      else
         if(type==POSITION_TYPE_SELL)
           {
            if(sl<=0.0)
              {
               double want=NormPrice(open+g_slDist);
               if(want-tick.ask<minStop+eps)
                 {
                  if(nowMs>=g_nextCloseMs && !ClosePositionMarket(ticket,"kein SL moeglich"))
                     g_nextCloseMs=nowMs+1000;
                 }
               else
                  if(nowMs>=g_nextModifyMs)
                     TrySetSL(ticket,want,tp,spread);
               continue;
              }
            double profit=open-tick.ask;
            if(profit<=g_trailStart+eps)
               continue;
            double newSL=NormPrice(tick.ask+trailDist);
            if(minDist>0.0 && newSL-tick.ask<minDist-eps)
               newSL=CeilPrice(tick.ask+minDist);
            if(newSL>sl-g_trailStep+eps)
               continue;
            if(freeze>0.0 && sl-tick.ask<=freeze+eps)
               continue;
            if(nowMs<g_nextModifyMs)
               continue;
            TrySetSL(ticket,newSL,tp,spread);
           }
     }
  }

//+------------------------------------------------------------------+
//| Ist die Position mit dieser ID laut Historie schon geschlossen?  |
//+------------------------------------------------------------------+
bool PositionClosedInHistory(const long posId)
  {
   if(posId==0)
      return(false);
   if(!HistorySelectByPosition((ulong)posId))
      return(false);
   double volIn=0.0;
   double volOut=0.0;
   int total=HistoryDealsTotal();
   for(int i=0; i<total; i++)
     {
      ulong deal=HistoryDealGetTicket(i);
      if(deal==0)
         continue;
      long   entry=HistoryDealGetInteger(deal,DEAL_ENTRY);
      double vol=HistoryDealGetDouble(deal,DEAL_VOLUME);
      if(entry==DEAL_ENTRY_IN)
         volIn+=vol;
      else
         if(entry==DEAL_ENTRY_OUT || entry==DEAL_ENTRY_OUT_BY)
            volOut+=vol;
         else
            if(entry==DEAL_ENTRY_INOUT)
               return(true);
     }
   return(volIn>0.0 && volOut>=volIn-0.0000001);
  }

//+------------------------------------------------------------------+
//| Was ist mit einer von uns gesetzten Order passiert?              |
//| Rueckgabe: 0 = erledigt/unbekannt, 1 = lebt noch,                |
//|            2 = warten (unterwegs), 3 = ausgefuehrt, Position     |
//|                muss gleich sichtbar werden                       |
//+------------------------------------------------------------------+
int ResolveTracked(ulong &ticket,const ulong liveTicket)
  {
   if(ticket==0)
      return(0);
   if(ticket==liveTicket)
      return(1);
   if(OrderSelect(ticket))
      return(1);
   if(HistoryOrderSelect(ticket))
     {
      long state=HistoryOrderGetInteger(ticket,ORDER_STATE);
      if(state==ORDER_STATE_FILLED || state==ORDER_STATE_PARTIAL)
        {
         long posId=HistoryOrderGetInteger(ticket,ORDER_POSITION_ID);
         if(posId==0)
            posId=(long)ticket;
         RememberPosId(posId);
         if(PositionClosedInHistory(posId))
           {
            ticket=0;
            return(0);
           }
         return(3);
        }
      //--- geloescht, abgelaufen oder abgelehnt
      ticket=0;
      return(0);
     }
   return(2);
  }

//+------------------------------------------------------------------+
//| Einmalige Umgebungspruefung (wiederholt, bis Daten da sind)      |
//+------------------------------------------------------------------+
bool EnsureReady()
  {
   if(g_ready)
      return(true);
   g_point=SymbolInfoDouble(g_symbol,SYMBOL_POINT);
   g_digits=(int)SymbolInfoInteger(g_symbol,SYMBOL_DIGITS);
   double vmin=SymbolInfoDouble(g_symbol,SYMBOL_VOLUME_MIN);
   if(g_point<=0.0 || vmin<=0.0)
     {
      g_status="Warte auf Symbol-Daten vom Server";
      return(false);
     }
   g_hedging=(AccountInfoInteger(ACCOUNT_MARGIN_MODE)==ACCOUNT_MARGIN_MODE_RETAIL_HEDGING);

   long orderMode=SymbolInfoInteger(g_symbol,SYMBOL_ORDER_MODE);
   if((orderMode&SYMBOL_ORDER_STOP)==0)
     {
      g_fatal=true;
      g_fatalText="Symbol erlaubt keine Stop-Orders";
     }
   if((orderMode&SYMBOL_ORDER_SL)==0)
     {
      g_fatal=true;
      g_fatalText="Symbol erlaubt keinen Stop-Loss - EA handelt nicht ohne SL";
     }
   long expMode=SymbolInfoInteger(g_symbol,SYMBOL_EXPIRATION_MODE);
   if((expMode&SYMBOL_EXPIRATION_GTC)!=0)
      g_typeTime=ORDER_TIME_GTC;
   else
      if((expMode&SYMBOL_EXPIRATION_DAY)!=0)
         g_typeTime=ORDER_TIME_DAY;
      else
        {
         g_typeTime=ORDER_TIME_GTC;
         LogInfo("Hinweis: Symbol meldet weder GTC- noch Tages-Orders - es wird GTC versucht");
        }

   if(InpLotMode==GSS_LOT_FIXED)
     {
      double vmax=SymbolInfoDouble(g_symbol,SYMBOL_VOLUME_MAX);
      if(InpLots<vmin-0.0000001 || (vmax>0.0 && InpLots>vmax+0.0000001))
        {
         g_fatal=true;
         g_fatalText="Lot "+DoubleToString(InpLots,2)+" ausserhalb Broker-Grenzen ("
                     +DoubleToString(vmin,2)+" - "+DoubleToString(vmax,2)+")";
        }
     }

//--- Abstaende auf das Tick-Raster des Symbols bringen
   g_entryDist=NormPrice(InpEntryDistance);
   g_slDist=NormPrice(InpStopLoss);
   g_tpDist=(InpTakeProfit>0.0 ? NormPrice(InpTakeProfit) : 0.0);
   g_trailStart=NormPrice(InpTrailStart);
   g_trailDist=NormPrice(InpTrailDistance);
   g_trailStep=NormPrice(InpTrailStep);
   if(g_trailStep<g_point)
      g_trailStep=g_point;
   if(g_entryDist<g_point || g_slDist<g_point || g_trailDist<g_point)
     {
      g_fatal=true;
      g_fatalText="Abstaende zu klein fuer dieses Symbol (kleiner als 1 Punkt)";
     }

   if(g_fatal)
     {
      LogInfo("STOPP: "+g_fatalText);
      g_ready=true;
      return(true);
     }

   double minStop=StopsDist();
   double freeze=FreezeDist();
   if(freeze>minStop)
      minStop=freeze;
   LogInfo("Bereit auf "+g_symbol+": Abstand "+PriceStr(g_entryDist)+", SL "+PriceStr(g_slDist)
           +", Trailing ab >"+PriceStr(g_trailStart)+" mit "+PriceStr(g_trailDist)
           +", Konto "+(g_hedging ? "Hedging" : "Netting")
           +", Broker-Mindestabstand "+PriceStr(minStop));
//--- Symbol-Daten des Brokers ins Log (hilft bei Rueckfragen)
   double tickSize=SymbolInfoDouble(g_symbol,SYMBOL_TRADE_TICK_SIZE);
   double tickValue=SymbolInfoDouble(g_symbol,SYMBOL_TRADE_TICK_VALUE);
   LogInfo("Symbol: Stellen "+IntegerToString(g_digits)
           +", Tick "+DoubleToString(tickSize,g_digits)
           +", Kontrakt "+DoubleToString(SymbolInfoDouble(g_symbol,SYMBOL_TRADE_CONTRACT_SIZE),2)
           +", Lot min/max/Schritt "+DoubleToString(vmin,2)+"/"
           +DoubleToString(SymbolInfoDouble(g_symbol,SYMBOL_VOLUME_MAX),2)+"/"
           +DoubleToString(SymbolInfoDouble(g_symbol,SYMBOL_VOLUME_STEP),2)
           +", Stops-Level "+IntegerToString(SymbolInfoInteger(g_symbol,SYMBOL_TRADE_STOPS_LEVEL))
           +", Freeze-Level "+IntegerToString(SymbolInfoInteger(g_symbol,SYMBOL_TRADE_FREEZE_LEVEL))
           +", Fuellmodus "+IntegerToString(SymbolInfoInteger(g_symbol,SYMBOL_FILLING_MODE))
           +", Ordermodus "+IntegerToString(orderMode)
           +", Ablaufmodus "+IntegerToString(expMode));
   if(InpLotMode==GSS_LOT_FIXED && tickSize>0.0 && tickValue>0.0)
     {
      double lots=NormVolume(InpLots);
      if(MathAbs(lots-InpLots)>0.0000001)
         LogInfo("Hinweis: Lot "+DoubleToString(InpLots,2)+" passt nicht zum Lot-Schritt - gehandelt wird "
                 +DoubleToString(lots,2));
      LogInfo("Verlust pro Stop-Loss bei Lot "+DoubleToString(lots,2)+": ca. "
              +DoubleToString(g_slDist/tickSize*tickValue*lots,2)+" "
              +AccountInfoString(ACCOUNT_CURRENCY)+" (ohne Kommission und Slippage)");
     }
   if(!g_hedging)
      LogInfo("Hinweis: Netting-Konto - nur EIN Trade pro Symbol, manuelle Trades auf "+g_symbol
              +" werden mit dem EA verrechnet");
   if(minStop>g_entryDist || minStop>g_trailDist)
      LogInfo("Hinweis: Broker-Mindestabstand ist groesser als die Einstellung - es wird der Mindestabstand benutzt (Verhalten weicht vom Video ab)");
   g_ready=true;
   return(true);
  }

//+------------------------------------------------------------------+
//| Kernlogik - wird bei jedem Tick, Timer und Deal aufgerufen       |
//+------------------------------------------------------------------+
void Manage()
  {
   if(!EnsureReady())
      return;
   if(g_fatal)
     {
      g_status="STOPP: "+g_fatalText;
      return;
     }
   MqlTick tick;
   if(!SymbolInfoTick(g_symbol,tick))
      return;
   if(tick.bid<=0.0 || tick.ask<=0.0 || tick.ask<tick.bid)
      return;
   if((ulong)tick.time_msc>g_lastTickMsc)
      g_lastTickMsc=(ulong)tick.time_msc;
   ulong    nowMs=NowMs();
   datetime now=ServerNow();

//--- Tagesstatistik (neuer Tag, neuer Deal oder alle 60 s)
   if(g_statsDirty || now>=g_dayStart+86400 || now<g_dayStart || nowMs-g_lastStatsMs>60000)
      RefreshDayStats();
   if(g_reqDay!=g_dayStart)
     {
      g_reqDay=g_dayStart;
      g_reqToday=0;
     }

   SGssScan st;
   ScanState(st);

   string why="";
   bool permitted=TradePermitted(why);

//--- A) Position offen: Gegenorder loeschen, SL nachziehen
   if(st.positions>0)
     {
      g_waitSinceMs=0;
      g_placeFails=0;
      g_nextPlaceMs=0;
      if(!permitted)
        {
         g_status="Position offen - "+why;
         return;
        }
      if(st.buyStops+st.sellStops>0)
         RemoveAllPendings("Position offen");
      ManagePositions(tick,now);
      g_status="Position offen - Trailing aktiv";
      return;
     }

//--- B) keine Position: von uns gesetzte Orders aufloesen
   g_modFails=0;
   g_trailStopFails=0;
   g_nextModifyMs=0;
   if(st.buyStops>0 && g_trkBuy==0)
      g_trkBuy=st.buyStopTicket;
   if(st.sellStops>0 && g_trkSell==0)
      g_trkSell=st.sellStopTicket;
   int rb=ResolveTracked(g_trkBuy,st.buyStopTicket);
   int rs=ResolveTracked(g_trkSell,st.sellStopTicket);
   if(rb>=2 || rs>=2)
     {
      if(g_waitSinceMs==0)
         g_waitSinceMs=nowMs;
      if(nowMs-g_waitSinceMs<=GSS_WAIT_TIMEOUT_MS)
        {
         //--- eine Order wurde ausgefuehrt: die andere muss weg, auch wenn die
         //--- Position im Terminal noch nicht sichtbar ist
         if((rb==3 || rs==3) && permitted && st.buyStops+st.sellStops>0)
            RemoveAllPendings("Gegenorder nach Ausfuehrung");
         g_status="Warte auf Terminal-Daten";
         return;
        }
      LogInfo("Terminal meldet Order #"+TicketStr(rb>=2 ? g_trkBuy : g_trkSell)
              +" nicht zurueck - Zustand wird neu aufgebaut");
      if(rb>=2)
         g_trkBuy=0;
      if(rs>=2)
         g_trkSell=0;
     }
   g_waitSinceMs=0;

   if(!permitted)
     {
      g_blockReason=why;
      g_status="Kein Handel: "+why;
      return;
     }

//--- doppelte Orders (z.B. nach manuellem Eingriff) entfernen
   if(st.buyStops>1 || st.sellStops>1)
     {
      RemoveDuplicates(st);
      g_status="Raeume doppelte Orders auf";
      return;
     }

   bool cancelPendings=true;
   bool allowed=EntryAllowed(tick,now,why,cancelPendings);
   int  legs=st.buyStops+st.sellStops;

   if(!allowed)
     {
      g_blockReason=why;
      if(legs>0 && cancelPendings)
         RemoveAllPendings(why);
      g_status="Pause: "+why;
      if(why!=g_lastLoggedBlock)
        {
         LogInfo("Pause: "+why);
         g_lastLoggedBlock=why;
        }
      return;
     }
   if(g_lastLoggedBlock!="")
     {
      LogInfo("Pause beendet");
      g_lastLoggedBlock="";
     }
   g_blockReason="";

//--- C) Paar vollstaendig: nichts tun (Orders bleiben statisch wie im Video)
   if(st.buyStops==1 && st.sellStops==1)
     {
      g_status="Warte auf Ausbruch (BUY STOP + SELL STOP aktiv)";
      return;
     }

//--- D) Paar fehlt oder ist unvollstaendig: nie eine einzelne Order liegen lassen
   if(legs>0)
     {
      if(!RemoveAllPendings("Paar unvollstaendig"))
        {
         g_status="Raeume unvollstaendiges Paar auf";
         return;
        }
     }
   if(nowMs<g_nextPlaceMs)
     {
      g_status=(g_placeNote!="" ? "Pause: "+g_placeNote : "Naechster Versuch gleich");
      return;
     }
   g_placeNote="";
   PlacePair(tick);
   if(g_placeNote!=g_placeNoteLogged)
     {
      if(g_placeNote!="")
         LogInfo("Pause: "+g_placeNote);
      g_placeNoteLogged=g_placeNote;
     }
   if(g_placeNote!="")
      g_status="Pause: "+g_placeNote;
   else if(g_trkBuy!=0 && g_trkSell!=0)
      g_status="Warte auf Ausbruch (BUY STOP + SELL STOP aktiv)";
   else
      g_status="Naechster Versuch gleich";
  }

//+------------------------------------------------------------------+
//| Statusanzeige im Chart                                           |
//+------------------------------------------------------------------+
void UpdatePanel()
  {
   if(!InpShowPanel)
      return;
   MqlTick tick;
   double spread=0.0;
   if(SymbolInfoTick(g_symbol,tick))
      spread=tick.ask-tick.bid;
   string text="GoldStraddleScalper  |  "+g_symbol+"\n";
   text+="Status: "+g_status+"\n";
   text+="Spread: "+DoubleToString(spread,g_digits)+"   Abstand: "+DoubleToString(g_entryDist+g_learnedExtra,g_digits)
         +"   SL: "+DoubleToString(g_slDist,g_digits)+"   Trailing: "+DoubleToString(g_trailDist,g_digits)+"\n";
   text+="Heute: "+DoubleToString(g_dayPL,2)+" "+AccountInfoString(ACCOUNT_CURRENCY)
         +"   Trades: "+IntegerToString(g_dayTrades)
         +"   Verluste in Folge: "+IntegerToString(g_consecLosses)
         +"   Anfragen: "+IntegerToString(g_reqToday)+"\n";
   Comment(text);
  }

//+------------------------------------------------------------------+
//| Expert initialization                                            |
//+------------------------------------------------------------------+
int OnInit()
  {
   g_symbol=_Symbol;
   g_tester=(MQLInfoInteger(MQL_TESTER)!=0);
   g_ready=false;
   g_fatal=false;
   g_fatalText="";
   g_status="Start";
   g_blockReason="";
   g_placeNote="";
   g_placeNoteLogged="";
   g_lastLoggedBlock="";
   g_learnedExtra=0.0;
   g_trkBuy=0;
   g_trkSell=0;
   g_waitSinceMs=0;
   g_nextPlaceMs=0;
   g_nextDeleteMs=0;
   g_nextModifyMs=0;
   g_nextCloseMs=0;
   g_placeFails=0;
   g_stopFails=0;
   g_modFails=0;
   g_trailStopFails=0;
   g_trailExtra=0.0;
   g_spreadCalmMs=0;
   g_lastFailText="";
   g_lastFailMs=0;
   g_lastTickMsc=0;
   g_statsDirty=true;
   g_dayStart=0;
   g_dayPL=0.0;
   g_dayTrades=0;
   g_consecLosses=0;
   g_lastCloseTime=0;
   g_lastStatsMs=0;
   g_reqToday=0;
   g_reqDay=0;
   g_posIdCount=0;
   g_posIdNext=0;
   g_newsLoaded=0;
   g_newsCount=0;
   g_pendFill=ORDER_FILLING_RETURN;
   g_typeTime=ORDER_TIME_GTC;

//--- Eingaben pruefen
   if(InpEntryDistance<=0.0 || InpStopLoss<=0.0 || InpTrailDistance<=0.0)
     {
      Print("GSS: Abstand, Stop-Loss und Trailing-Abstand muessen groesser als 0 sein");
      return(INIT_PARAMETERS_INCORRECT);
     }
   if(InpTakeProfit<0.0 || InpTrailStart<0.0 || InpTrailStep<0.0 || InpTrailMinIntervalMs<0)
     {
      Print("GSS: Take-Profit, Trailing-Start und Trailing-Schritt duerfen nicht negativ sein");
      return(INIT_PARAMETERS_INCORRECT);
     }
   if(InpLotMode==GSS_LOT_FIXED && InpLots<=0.0)
     {
      Print("GSS: Lot muss groesser als 0 sein");
      return(INIT_PARAMETERS_INCORRECT);
     }
   if(InpLotMode==GSS_LOT_RISK && (InpRiskPercent<=0.0 || InpRiskPercent>100.0))
     {
      Print("GSS: Risiko in % muss zwischen 0 und 100 liegen");
      return(INIT_PARAMETERS_INCORRECT);
     }
   g_minStart=ParseHHMM(InpTimeStart,0);
   g_minEnd=ParseHHMM(InpTimeEnd,24*60);

   EventSetTimer(1);
   EnsureReady();
   UpdatePanel();
   return(INIT_SUCCEEDED);
  }

//+------------------------------------------------------------------+
//| Expert deinitialization                                          |
//+------------------------------------------------------------------+
void OnDeinit(const int reason)
  {
   EventKillTimer();
//--- beim Entfernen des EA keine verwaisten Stop-Orders liegen lassen
   bool keep=(reason==REASON_CHARTCHANGE || reason==REASON_PARAMETERS || reason==REASON_RECOMPILE
              || reason==REASON_TEMPLATE || reason==REASON_ACCOUNT);
   if(InpDeletePendingsOnRemove && !keep && g_ready && !g_fatal)
     {
      string why="";
      if(TradePermitted(why))
        {
         g_nextDeleteMs=0;
         RemoveAllPendings("EA entfernt");
        }
     }
   if(InpShowPanel)
      Comment("");
  }

//+------------------------------------------------------------------+
//| Tick                                                             |
//+------------------------------------------------------------------+
void OnTick()
  {
   Manage();
  }

//+------------------------------------------------------------------+
//| Timer (1 s): Sicherheitsnetz ohne Ticks + Anzeige                |
//+------------------------------------------------------------------+
void OnTimer()
  {
   Manage();
   UpdatePanel();
  }

//+------------------------------------------------------------------+
//| Sofort auf Ausfuehrungen reagieren                               |
//+------------------------------------------------------------------+
void OnTradeTransaction(const MqlTradeTransaction &trans,
                        const MqlTradeRequest &request,
                        const MqlTradeResult &result)
  {
   if(trans.type!=TRADE_TRANSACTION_DEAL_ADD)
      return;
   if(trans.symbol!=g_symbol)
      return;
   g_statsDirty=true;
//--- Einstieg einer eigenen Order: Gegenorder sofort loeschen, auch wenn das
//--- Terminal die neue Position noch nicht in der Liste zeigt
   if(g_ready && !g_fatal && trans.deal!=0 && HistoryDealSelect(trans.deal))
     {
      long magic=HistoryDealGetInteger(trans.deal,DEAL_MAGIC);
      long entry=HistoryDealGetInteger(trans.deal,DEAL_ENTRY);
      long posId=HistoryDealGetInteger(trans.deal,DEAL_POSITION_ID);
      if(magic==InpMagic && entry==DEAL_ENTRY_IN)
        {
         RememberPosId(posId);
         string why="";
         if(TradePermitted(why) && !PositionClosedInHistory(posId))
           {
            g_nextDeleteMs=0;
            RemoveAllPendings("Gegenorder nach Ausfuehrung");
           }
        }
     }
   Manage();
  }
//+------------------------------------------------------------------+
