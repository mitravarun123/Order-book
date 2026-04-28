# 📈 Order Matching Engine (C++)

A simplified **limit order book and matching engine** implemented in C++, inspired by modern electronic exchanges.

This project demonstrates how trading systems handle **order matching, partial fills, and order lifecycle management** using efficient data structures.

---

## 🚀 Features

### 🧾 Order Types
- **Good-Till-Cancel (GTC)** — stays in the order book until filled or canceled  
- **Fill-And-Kill (FAK)** — executes immediately or gets canceled  

### 🔄 Core Functionality
- Price-time priority matching (**FIFO within price levels**)  
- Buy and Sell order handling  
- Partial and complete fills  
- Order cancellation  
- Order modification  
- Trade generation  

---

## 🏗️ Design Overview

### 📌 Data Structures

| Component        | Structure Used              |
|------------------|---------------------------|
| Price Levels     | `std::map` (sorted)       |
| Orders per Level | `std::list` (FIFO queue)  |
| Order Lookup     | `std::unordered_map`      |

---

### ⚙️ Matching Logic

- **Best Bid** = highest price in bids  
- **Best Ask** = lowest price in asks  

Orders match when:

```cpp
bid_price >= ask_price
```

Matching continues until:
- One side becomes empty  
- Prices no longer cross  

---

## 📦 Key Classes

### `Order`
Represents an order with:
- ID, side, price, quantity  
- Remaining quantity tracking  
- Fill handling  

---

### `OrderModify`
- Used to update existing orders  
- Converts modification into a new order  

---

### `Trade`
- Represents executed trades between bid and ask  

---

### `OrderBook`
Core engine responsible for:
- Adding orders  
- Matching orders  
- Cancelling orders  
- Maintaining order book state  

---

## ⚡ Complexity

| Operation     | Complexity |
|---------------|-----------|
| Add Order     | O(log N)  |
| Cancel Order  | O(1)      |
| Match Orders  | O(K)      |

*K = number of trades executed*

---

## 🧠 Key Learnings

- Iterator invalidation can break matching logic  
- FIFO ordering is critical for fairness  
- Edge cases (partial fills, empty book) must be handled carefully  
- Efficient data structures are key to performance  

---

## 🛠️ How to Build

### Requirements
- C++20 (for `std::format`)
- GCC / Clang / MSVC

### Compile
```bash
g++ -std=c++20 -O2 main.cpp -o orderbook
```

### Run
```bash
./orderbook
```

---

## 📌 Future Improvements

- Market Orders  
- IOC (Immediate-Or-Cancel) orders  
- Latency optimizations  
- Multi-threaded / lock-free design  
- Performance benchmarking  

---

## 🎯 Use Cases

- Understanding exchange systems  
- Quant / HFT interview preparation  
- Systems design practice  

---

## 🤝 Contributions

Feel free to fork, improve, and experiment.

---

## ⭐ Note

This is a **learning-focused implementation**, not production-ready.  
However, it closely reflects how real-world matching engines are structured.
