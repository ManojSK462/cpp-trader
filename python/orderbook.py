"""
Pure Python limit order book and matching engine.
Equivalent algorithm to the C++ implementation for fair comparison.
"""

from collections import deque
from dataclasses import dataclass
from enum import IntEnum
from typing import Optional


class Side(IntEnum):
    BUY = 0
    SELL = 1


class OrderType(IntEnum):
    LIMIT = 0
    MARKET = 1
    CANCEL = 2


@dataclass
class Order:
    id: int
    side: Side
    type: OrderType
    price: float
    quantity: int
    timestamp: int


@dataclass
class Trade:
    buy_order_id: int
    sell_order_id: int
    price: float
    quantity: int
    timestamp: int


class OrderBook:
    def __init__(self):
        # price -> deque of Orders
        self.bids: dict[float, deque[Order]] = {}
        self.asks: dict[float, deque[Order]] = {}
        # order_id -> (side, price)
        self.order_index: dict[int, tuple[Side, float]] = {}

    def add(self, order: Order):
        self.order_index[order.id] = (order.side, order.price)
        if order.side == Side.BUY:
            self.bids.setdefault(order.price, deque()).append(order)
        else:
            self.asks.setdefault(order.price, deque()).append(order)

    def cancel(self, order_id: int) -> bool:
        info = self.order_index.pop(order_id, None)
        if info is None:
            return False

        side, price = info
        book = self.bids if side == Side.BUY else self.asks
        queue = book.get(price)
        if queue is None:
            return False

        for i, o in enumerate(queue):
            if o.id == order_id:
                del queue[i]
                if not queue:
                    del book[price]
                return True
        return False

    def best_bid(self) -> Optional[Order]:
        if not self.bids:
            return None
        best_price = max(self.bids.keys())
        queue = self.bids[best_price]
        return queue[0] if queue else None

    def best_ask(self) -> Optional[Order]:
        if not self.asks:
            return None
        best_price = min(self.asks.keys())
        queue = self.asks[best_price]
        return queue[0] if queue else None

    def consume_best_bid(self, fill_qty: int) -> bool:
        if not self.bids:
            return False
        best_price = max(self.bids.keys())
        queue = self.bids[best_price]
        if not queue:
            return False

        front = queue[0]
        if fill_qty >= front.quantity:
            self.order_index.pop(front.id, None)
            queue.popleft()
            if not queue:
                del self.bids[best_price]
        else:
            front.quantity -= fill_qty
        return True

    def consume_best_ask(self, fill_qty: int) -> bool:
        if not self.asks:
            return False
        best_price = min(self.asks.keys())
        queue = self.asks[best_price]
        if not queue:
            return False

        front = queue[0]
        if fill_qty >= front.quantity:
            self.order_index.pop(front.id, None)
            queue.popleft()
            if not queue:
                del self.asks[best_price]
        else:
            front.quantity -= fill_qty
        return True

    @property
    def order_count(self) -> int:
        return len(self.order_index)


class MatchingEngine:
    def __init__(self):
        self.book = OrderBook()
        self.trade_count = 0

    def process(self, order: Order) -> list[Trade]:
        if order.type == OrderType.CANCEL:
            self.book.cancel(order.id)
            return []

        if order.side == Side.BUY:
            return self._match_buy(order)
        else:
            return self._match_sell(order)

    def _match_buy(self, order: Order) -> list[Trade]:
        trades = []
        while order.quantity > 0:
            best = self.book.best_ask()
            if best is None:
                break
            if order.type == OrderType.LIMIT and order.price < best.price:
                break

            fill_qty = min(order.quantity, best.quantity)
            trades.append(Trade(
                buy_order_id=order.id,
                sell_order_id=best.id,
                price=best.price,
                quantity=fill_qty,
                timestamp=order.timestamp,
            ))
            order.quantity -= fill_qty
            self.book.consume_best_ask(fill_qty)
            self.trade_count += 1

        if order.quantity > 0 and order.type == OrderType.LIMIT:
            self.book.add(order)

        return trades

    def _match_sell(self, order: Order) -> list[Trade]:
        trades = []
        while order.quantity > 0:
            best = self.book.best_bid()
            if best is None:
                break
            if order.type == OrderType.LIMIT and order.price > best.price:
                break

            fill_qty = min(order.quantity, best.quantity)
            trades.append(Trade(
                buy_order_id=best.id,
                sell_order_id=order.id,
                price=best.price,
                quantity=fill_qty,
                timestamp=order.timestamp,
            ))
            order.quantity -= fill_qty
            self.book.consume_best_bid(fill_qty)
            self.trade_count += 1

        if order.quantity > 0 and order.type == OrderType.LIMIT:
            self.book.add(order)

        return trades
