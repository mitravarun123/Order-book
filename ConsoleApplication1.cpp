#include <iostream>
#include <map>
#include <list>
#include <set>
#include <cmath>
#include <ctime>
#include <deque>
#include <queue>
#include <stack>
#include <limits>
#include <string>
#include <vector>
#include <numeric>
#include <algorithm>
#include <unordered_map>
#include <memory>
#include <variant>
#include <optional>
#include <tuple>
#include <format>
using namespace std;





enum class OrderType {
	GoodTillCancel,
	FillAndKill
};

enum class Side {
	Buy,
	Sell
};

using Price = std::int32_t;
using Quantity = std::uint32_t;
using OrderId = std::uint64_t;

struct LevelInfo {
	Price    price;
	Quantity quantity;
};

using LevelInfos = vector<LevelInfo>;

class OrderbookLevelInfos {
public:
	OrderbookLevelInfos(const LevelInfos& bids, const LevelInfos& asks)
		: bids_(bids)
		, asks_(asks)
	{
	}

	const LevelInfos& getBids() const { return bids_; }
	const LevelInfos& getAsks() const { return asks_; }

private:
	LevelInfos bids_;
	LevelInfos asks_;
};

class Order {
public:
	Order(OrderType orderType, OrderId orderID, Side side,
		Price price, Quantity quantity)
		: orderType_{ orderType }
		, orderID_{ orderID }
		, side_{ side }
		, price_{ price }
		, initialQuantity_{ quantity }   
		, remainingQuantity_{ quantity }  
	{
	}

	OrderId   GetOrderID()   const { return orderID_; }
	Side      GetSide()      const { return side_; }
	Price     GetPrice()     const { return price_; }
	OrderType GetOrderType() const { return orderType_; }

	Quantity GetInitialQuantity()   const { return initialQuantity_; }    
	Quantity GetRemainingQuantity() const { return remainingQuantity_; }  
	Quantity GetFilledQuantity()    const { return initialQuantity_ - remainingQuantity_; } 
	bool     IsFilled()             const { return GetRemainingQuantity() == 0; }

	void Fill(Quantity quantity)
	{
		if (quantity > GetRemainingQuantity())
			throw std::logic_error(
				std::format("Order ({}) cannot be filled for more than its remaining quantity.", GetOrderID())
			);
		remainingQuantity_ -= quantity;  // FIX
	}

private:
	OrderType orderType_;
	OrderId   orderID_;
	Side      side_;
	Price     price_;
	Quantity  initialQuantity_;   
	Quantity  remainingQuantity_; 
};

using OrderPointer = std::shared_ptr<Order>;
using OrderPointers = std::list<OrderPointer>;

class OrderModify {
public:
	OrderModify(OrderId orderId, Side side, Price price, Quantity quantity)
		: orderId_{ orderId }
		, side_{ side }
		, price_{ price }
		, quantity_{ quantity }
	{
	}

	OrderId  GetOrderID()  const { return orderId_; }
	Side     GetSide()     const { return side_; }
	Price    GetPrice()    const { return price_; }
	Quantity GetQuantity() const { return quantity_; }

	OrderPointer ToOrderPointer(OrderType type) const {
		return std::make_shared<Order>(
			type,
			GetOrderID(),
			GetSide(),
			GetPrice(),
			GetQuantity()
		);
	}

private:
	OrderId  orderId_;
	Side     side_;
	Price    price_;
	Quantity quantity_;
};

struct TradeInfo {
	OrderId  orderId_;
	Price    price_;
	Quantity quantity_;
};

class Trade {
public:
	Trade(const TradeInfo& bidTrade, const TradeInfo& askTrade)
		: bidTrade_{ bidTrade }
		, askTrade_{ askTrade }
	{
	}

	const TradeInfo& GetBidTrade() const { return bidTrade_; }
	const TradeInfo& GetAskTrade() const { return askTrade_; }

private:
	TradeInfo bidTrade_;
	TradeInfo askTrade_;
};

using Trades = std::vector<Trade>;

class OrderBook {
private:
	struct OrderEntry {
		OrderPointer            order_{ nullptr };
		OrderPointers::iterator location_;
	};

	map<Price, OrderPointers, std::greater<Price>> bids_;
	map<Price, OrderPointers, std::less<Price>>    asks_;
	unordered_map<OrderId, OrderEntry>             orders_;

	bool CanMatch(Side side, Price price) const
	{
		if (side == Side::Buy) {
			if (asks_.empty()) return false;
			const auto& [bestAsk, _] = *asks_.begin();
			return price >= bestAsk;
		}
		else {
			if (bids_.empty()) return false;
			const auto& [bestBid, _] = *bids_.begin();
			return price <= bestBid;
		}
	}

	Trades MatchOrders()
	{
		Trades trades;
		trades.reserve(orders_.size());

		while (true) {
			if (bids_.empty() || asks_.empty())
				break;

			auto& [bidPrice, bids] = *bids_.begin();
			auto& [askPrice, asks] = *asks_.begin();

			if (bidPrice < askPrice)
				break;

			while (!bids.empty() && !asks.empty()) {
				auto& bid = bids.front();
				auto& ask = asks.front();

				Quantity quantity = std::min(bid->GetRemainingQuantity(), ask->GetRemainingQuantity());

				OrderId bidOrderId = bid->GetOrderID();
				OrderId askOrderId = ask->GetOrderID();
				Price   savedBidPrice = bid->GetPrice();
				Price   savedAskPrice = ask->GetPrice();

				bid->Fill(quantity);
				ask->Fill(quantity);

				if (bid->IsFilled()) {
					bids.pop_front();
					orders_.erase(bidOrderId);
				}

				if (ask->IsFilled()) {
					asks.pop_front();
					orders_.erase(askOrderId);
				}

				if (bids.empty())
					bids_.erase(bidPrice);
				if (asks.empty())
					asks_.erase(askPrice);


				trades.push_back(Trade(
					TradeInfo{ bidOrderId, savedBidPrice, quantity },
					TradeInfo{ askOrderId, savedAskPrice, quantity }
				));
			}
		}

		if (!bids_.empty()) {
			auto& [_, bids] = *bids_.begin();
			auto& order = bids.front();
			if (order->GetOrderType() == OrderType::FillAndKill)
				CancelOrder(order->GetOrderID());
		}

		if (!asks_.empty()) {
			auto& [_, asks] = *asks_.begin();
			auto& order = asks.front();
			if (order->GetOrderType() == OrderType::FillAndKill)
				CancelOrder(order->GetOrderID());
		}

		return trades;
	}

public:
	Trades AddOrder(OrderPointer order)
	{
		if (orders_.contains(order->GetOrderID()))
			return {};

		if (order->GetOrderType() == OrderType::FillAndKill && !CanMatch(order->GetSide(), order->GetPrice()))
			return {};

		OrderPointers::iterator iterator;

		if (order->GetSide() == Side::Buy) {
			auto& orders = bids_[order->GetPrice()];
			orders.push_back(order);
			iterator = std::next(orders.begin(), orders.size() - 1);
		}
		else {
			auto& orders = asks_[order->GetPrice()];
			orders.push_back(order);
			iterator = std::next(orders.begin(), orders.size() - 1);
		}

		orders_.insert({ order->GetOrderID(), OrderEntry{ order, iterator } });
		return MatchOrders();
	}

	void CancelOrder(OrderId orderId)
	{
		if (!orders_.contains(orderId))
			return;

		const auto& [order, orderIterator] = orders_.at(orderId);
		orders_.erase(orderId);

		if (order->GetSide() == Side::Sell) {
			auto price = order->GetPrice();
			auto& orders = asks_.at(price);
			orders.erase(orderIterator);
			if (orders.empty())
				asks_.erase(price);
		}
		else {
			auto price = order->GetPrice();
			auto& orders = bids_.at(price);
			orders.erase(orderIterator);
			if (orders.empty())
				bids_.erase(price);
		}
	}


	Trades ModifyOrder(OrderModify order)
	{
		if (!orders_.contains(order.GetOrderID()))
			return {};

		const auto& [existingOrder, orderIterator] = orders_.at(order.GetOrderID());
		CancelOrder(order.GetOrderID());
		return AddOrder(order.ToOrderPointer(existingOrder->GetOrderType()));
	}

	std::size_t Size() const { return orders_.size(); }

	OrderbookLevelInfos GetOrderInfos() const
	{
		LevelInfos bidInfos;
		LevelInfos askInfos;
		bidInfos.reserve(bids_.size());
		askInfos.reserve(asks_.size());

		auto CreateLevelInfos = [](Price price, const OrderPointers& orders) {
			return LevelInfo{
				price,
				std::accumulate(
					orders.begin(),
					orders.end(),
					(Quantity)0,
					[](Quantity runningSum, const OrderPointer& order) {
						return runningSum + order->GetRemainingQuantity();
					}
				)
			};
			};

		for (const auto& [price, orders] : bids_)
			bidInfos.push_back(CreateLevelInfos(price, orders));

		for (const auto& [price, orders] : asks_)
			askInfos.push_back(CreateLevelInfos(price, orders));

		return { bidInfos, askInfos };
	}
};

int main() {
	OrderBook orderbook;
	auto trades1 = orderbook.AddOrder(std::make_shared<Order>(OrderType::GoodTillCancel, 1, Side::Buy, 100, 10));
	auto trades2 = orderbook.AddOrder(std::make_shared<Order>(OrderType::GoodTillCancel, 2, Side::Buy, 101, 5));
	auto trades3 = orderbook.AddOrder(std::make_shared<Order>(OrderType::GoodTillCancel, 3, Side::Buy, 99, 8));
	auto trades4 = orderbook.AddOrder(std::make_shared<Order>(OrderType::GoodTillCancel, 4, Side::Sell, 102, 6));
	auto trades5 = orderbook.AddOrder(std::make_shared<Order>(OrderType::GoodTillCancel, 5, Side::Sell, 103, 4));

	std::cout << "=== After initial orders ===\n";
	std::cout << "Orderbook size: " << orderbook.Size() << "\n";

	auto printLevels = [](const OrderbookLevelInfos& infos) {
		std::cout << "  Bids:\n";
		for (const auto& bid : infos.getBids())
			std::cout << "    Price: " << bid.price << "  Qty: " << bid.quantity << "\n";
		std::cout << "  Asks:\n";
		for (const auto& ask : infos.getAsks())
			std::cout << "    Price: " << ask.price << "  Qty: " << ask.quantity << "\n";
		};

	printLevels(orderbook.GetOrderInfos());

	std::cout << "\n=== Adding Sell order at price 100, qty 7 (matches bid) ===\n";
	auto trades6 = orderbook.AddOrder(std::make_shared<Order>(OrderType::GoodTillCancel, 6, Side::Sell, 100, 7));

	std::cout << "Trades executed: " << trades6.size() << "\n";
	for (const auto& trade : trades6) {
		std::cout << "  Trade -> Bid OrderId: " << trade.GetBidTrade().orderId_
			<< "  Ask OrderId: " << trade.GetAskTrade().orderId_
			<< "  Price: " << trade.GetBidTrade().price_
			<< "  Qty: " << trade.GetBidTrade().quantity_ << "\n";
	}

	std::cout << "Orderbook size after trade: " << orderbook.Size() << "\n";
	printLevels(orderbook.GetOrderInfos());


	std::cout << "\n=== Cancelling order 3 (Buy at 99) ===\n";
	orderbook.CancelOrder(3);
	std::cout << "Orderbook size: " << orderbook.Size() << "\n";
	printLevels(orderbook.GetOrderInfos());


	std::cout << "\n=== Modifying order 2 (Buy at 101, qty 5) -> new qty 10 ===\n";
	auto trades7 = orderbook.ModifyOrder(OrderModify(2, Side::Buy, 101, 10));
	std::cout << "Trades from modify: " << trades7.size() << "\n";
	std::cout << "Orderbook size: " << orderbook.Size() << "\n";
	printLevels(orderbook.GetOrderInfos());


	std::cout << "\n=== FillAndKill Buy at 102, qty 3 (matches ask at 102) ===\n";
	auto trades8 = orderbook.AddOrder(std::make_shared<Order>(OrderType::FillAndKill, 7, Side::Buy, 102, 3));
	std::cout << "Trades executed: " << trades8.size() << "\n";
	for (const auto& trade : trades8) {
		std::cout << "  Trade -> Bid OrderId: " << trade.GetBidTrade().orderId_
			<< "  Ask OrderId: " << trade.GetAskTrade().orderId_
			<< "  Price: " << trade.GetBidTrade().price_
			<< "  Qty: " << trade.GetBidTrade().quantity_ << "\n";
	}
	std::cout << "Orderbook size: " << orderbook.Size() << "\n";
	printLevels(orderbook.GetOrderInfos());

	std::cout << "\n=== FillAndKill Buy at 90, qty 5 (no match, discarded) ===\n";
	auto trades9 = orderbook.AddOrder(std::make_shared<Order>(OrderType::FillAndKill, 8, Side::Buy, 90, 5));
	std::cout << "Trades executed: " << trades9.size() << "\n";
	std::cout << "Orderbook size (unchanged): " << orderbook.Size() << "\n";
	return 0;
}