// Thin adapter between the scenario tests and the simulator API (sim.h).
#pragma once
#include <string>

struct PendingInfo  { bool found; ulong ticket; double price, sl, tp, volume; long long magic; };
struct PositionInfo { bool found; ulong ticket; ENUM_POSITION_TYPE type; double open, sl, tp, volume; long long magic; };

static inline Sim& SM() { return TheSim(); }

// worst-case history semantics on by default: History*Get* only work on the selected list
static inline SimConfig A_DefaultConfig() { SimConfig c; c.strict_history=true; return c; }
static inline long long A_Time(int y,int mo,int d,int h,int mi,int s) { return (long long)Sim::T(y,mo,d,h,mi,s); }

static inline void A_Reset(SimConfig cfg, long long startSec)
  {
   cfg.start_time=(datetime)startSec;
   SM().Reset(cfg);
   SIM_BIND_EA(SM());
  }
static inline int  A_Start() { return SM().Start(); }
static inline void A_Stop(int reason) { SM().Stop(reason); }
static inline void A_Restart(int reason) { SM().Restart(reason); }
static inline void A_Tick(double bid,double ask,long long ms) { SM().Tick(bid,ask,ms); }
static inline void A_FailNext(int action,uint rc,int count,int skip) { SM().failNext(action,rc,count,skip); }
static inline void A_ClearFailures() { SM().clearFaults(); }

static inline long long OurMagic() { return (long long)InpMagic; }

// ---- terminal view (what the EA can see)
static inline int A_CountPending(ENUM_ORDER_TYPE t)
  {
   int n=0;
   for(int i=0;i<SM().OrdersVisible();i++)
     {
      const SimOrder *o=SM().OrderVisibleAt(i);
      if(o && o->type==t && (long long)o->magic==OurMagic()) n++;
     }
   return n;
  }
static inline PendingInfo A_Pending(ENUM_ORDER_TYPE t)
  {
   PendingInfo p{false,0,0,0,0,0,0};
   for(const SimOrder &o : SM().pending)
      if(o.type==t && (long long)o.magic==OurMagic())
        { p.found=true; p.ticket=o.ticket; p.price=o.price_open; p.sl=o.sl; p.tp=o.tp; p.volume=o.volume_current; p.magic=(long long)o.magic; break; }
   return p;
  }
static inline bool A_PendingExists(ulong ticket) { return SM().findPendingByTicket(ticket)!=nullptr; }
static inline int A_CountPositions() { return SM().countPositions(OurMagic()); }
static inline PositionInfo PosFrom(const SimPosition &s)
  {
   PositionInfo p{true,s.ticket,s.type,s.price_open,s.sl,s.tp,s.volume,(long long)s.magic};
   return p;
  }
static inline PositionInfo A_Position(int idx)
  {
   int k=0;
   for(const SimPosition &s : SM().positions)
      if((long long)s.magic==OurMagic())
        { if(k==idx) return PosFrom(s); k++; }
   PositionInfo none{false,0,POSITION_TYPE_BUY,0,0,0,0,0};
   return none;
  }
// ---- server view (independent of terminal lag)
static inline int A_ServerPendingCount(ENUM_ORDER_TYPE t) { return SM().countPending((int)t, OurMagic()); }
static inline int A_ServerPositionCount() { return SM().countPositions(OurMagic()); }
static inline PositionInfo A_ServerPosition(int idx) { return A_Position(idx); }

static inline double A_Balance() { return SM().balance; }
static inline double A_LastBid() { MqlTick t; SymbolInfoTick(SM().cfg.symbol,t); return t.bid; }
static inline int A_RequestCount()
  {
   int n=0;
   for(const SimRequestLogEntry &e : SM().requestLog) if(!e.client) n++;
   return n;
  }
// requests rejected by the broker rules themselves (not by injected faults)
static inline int A_RejectedCount()
  {
   int n=0;
   for(const SimRequestLogEntry &e : SM().requestLog) if(!e.client && !e.ok && !e.injected) n++;
   return n;
  }
static inline std::string A_LastComment() { return SM().lastComment; }
static inline void A_SetTerminalTradeAllowed(bool on) { SM().cfg.terminal_trade_allowed=on; }
static inline int A_ClosedTradeCount()
  {
   int n=0;
   for(const SimDeal &d : SM().historyDeals) if(d.entry==DEAL_ENTRY_OUT || d.entry==DEAL_ENTRY_INOUT || d.entry==DEAL_ENTRY_OUT_BY) n++;
   return n;
  }
static inline double A_SumDealResults()
  {
   double s=0;
   for(const SimDeal &d : SM().historyDeals) s+=d.profit+d.swap+d.commission+d.fee;
   return s;
  }
static inline void A_StripPositionSL(int idx)
  {
   int k=0;
   for(SimPosition &s : SM().positions)
      if((long long)s.magic==OurMagic())
        { if(k==idx) { s.sl=0.0; return; } k++; }
  }
static inline void A_AddNews(long long timeSec,bool high)
  {
   SM().AddCalendarEvent((datetime)timeSec, "USD", high ? CALENDAR_IMPORTANCE_HIGH : CALENDAR_IMPORTANCE_LOW, high ? "NFP" : "minor", "US");
  }
// a pending order placed "by hand" (terminal), with an arbitrary magic
static inline ulong A_PlaceForeignPending(ENUM_ORDER_TYPE t,double price,ulong magic)
  {
   MqlTradeRequest r;
   ZeroMemory(r);
   r.action=TRADE_ACTION_PENDING; r.symbol=SM().cfg.symbol; r.volume=0.10; r.type=t; r.price=price;
   r.magic=magic; r.type_filling=ORDER_FILLING_RETURN; r.type_time=ORDER_TIME_GTC;
   size_t before=SM().pending.size();
   if(!SM().ClientSend(r)) return 0;
   SM().Pump();
   if(SM().pending.size()<=before) return 0;
   return SM().pending.back().ticket;
  }
