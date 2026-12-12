#include <iostream>
#include <memory>
#include <vector>

using namespace std;

enum class ItemType { COKE, PEPSI, JUICE, SODA };

class Item {
private:
  ItemType type;
  int price;

public:
  Item(ItemType type, int price) : type(type), price(price) {}

  ItemType getType() const { return type; }
  int getPrice() const { return price; }
};

enum class Coin { ONE = 1, TWO = 2, FIVE = 5, TEN = 10 };

class ItemShelf {
private:
  int code;
  vector<unique_ptr<Item>> items;

public:
  explicit ItemShelf(int code) : code(code) {}

  void addItem(unique_ptr<Item> item) { items.push_back(move(item)); }

  bool isEmpty() const { return items.empty(); }

  Item *getItem() const {
    return items.empty() ? nullptr : items.front().get();
  }

  void removeItem() {
    if (!items.empty()) {
      items.erase(items.begin());
    }
  }

  int getCode() const { return code; }
};

class Inventory {
private:
  vector<unique_ptr<ItemShelf>> shelves;

public:
  void addShelf(unique_ptr<ItemShelf> shelf) {
    shelves.push_back(move(shelf));
  }

  ItemShelf *getShelf(int code) const {
    for (const auto &shelf : shelves) {
      if (shelf->getCode() == code) {
        return shelf.get();
      }
    }
    return nullptr;
  }

  const vector<unique_ptr<ItemShelf>> &getShelves() const { return shelves; }
};

class VendingMachine;

enum class StateType { IDLE, HAS_MONEY, SELECTION, DISPENSE };

class VendingMachineState {
public:
  virtual ~VendingMachineState() = default;
  virtual string getStateName() const = 0;
  virtual void insertCoin(VendingMachine &machine, Coin coin) = 0;
  virtual void selectCode(VendingMachine &machine, int code) = 0;
  virtual void dispenseProduct(VendingMachine &machine) = 0;
  virtual void returnCoins(VendingMachine &machine) = 0;
};

class IdleState;
class HasMoneyState;
class SelectionState;
class DispenseState;

class VendingMachine {
private:
  Inventory inventory;
  vector<Coin> insertedCoins;
  unique_ptr<VendingMachineState> curstate;
  int selectedCode = -1;

  friend class IdleState;
  friend class HasMoneyState;
  friend class SelectionState;
  friend class DispenseState;

  void setState(unique_ptr<VendingMachineState> state) {
    curstate = move(state);
  }

  void changeState(StateType state);

  void addCoin(Coin coin) { insertedCoins.push_back(coin); }

  void clearPayment() {
    insertedCoins.clear();
    selectedCode = -1;
  }

  void setSelectedCode(int code) { selectedCode = code; }

  int getSelectedCode() const { return selectedCode; }

  void resetSelection() { selectedCode = -1; }

public:
  VendingMachine();

  Inventory &getInventory() { return inventory; }
  const Inventory &getInventory() const { return inventory; }

  void insertCoin(Coin coin) { curstate->insertCoin(*this, coin); }
  void selectCode(int code) { curstate->selectCode(*this, code); }
  void dispenseProduct() { curstate->dispenseProduct(*this); }
  void returnCoins() { curstate->returnCoins(*this); }

  int getBalance() const {
    int total = 0;
    for (Coin coin : insertedCoins) {
      total += static_cast<int>(coin);
    }
    return total;
  }

  string getStateName() const { return curstate->getStateName(); }

  void displayInventory() const {
    cout << "\nInventory\n";
    for (const auto &shelf : inventory.getShelves()) {
      cout << "Shelf : " << shelf->getCode();
      cout << (shelf->isEmpty() ? " -> Empty\n" : " -> Available\n");
    }
  }

  // Retained for compatibility with the original example.
  void desplayInventory() const { displayInventory(); }
};

class IdleState : public VendingMachineState {
public:
  string getStateName() const override { return "IDLE"; }

  void insertCoin(VendingMachine &machine, Coin coin) override {
    machine.addCoin(coin);
    machine.changeState(StateType::HAS_MONEY);
    cout << "Inserted Coin : " << static_cast<int>(coin) << endl;
  }

  void selectCode(VendingMachine &, int) override {
    cout << "Insert Coin First\n";
  }

  void dispenseProduct(VendingMachine &) override {
    cout << "Insert Coin and Select Product First\n";
  }

  void returnCoins(VendingMachine &) override {
    cout << "No Coins to Return\n";
  }
};

class HasMoneyState : public VendingMachineState {
public:
  string getStateName() const override { return "HAS_MONEY"; }

  void insertCoin(VendingMachine &machine, Coin coin) override {
    machine.addCoin(coin);
    cout << "Inserted Coin : " << static_cast<int>(coin) << endl;
  }

  void selectCode(VendingMachine &machine, int code) override {
    ItemShelf *shelf = machine.inventory.getShelf(code);
    if (shelf == nullptr) {
      cout << "Invalid Code\n";
      return;
    }
    machine.setSelectedCode(code);
    machine.changeState(StateType::SELECTION);
    cout << "Selected Product Code : " << code << endl;
  }

  void dispenseProduct(VendingMachine &) override {
    cout << "Select Product First\n";
  }

  void returnCoins(VendingMachine &machine) override {
    cout << "Change Returned : " << machine.getBalance() << endl;
    machine.clearPayment();
    machine.changeState(StateType::IDLE);
  }
};

class SelectionState : public VendingMachineState {
public:
  string getStateName() const override { return "SELECTION"; }

  void insertCoin(VendingMachine &machine, Coin coin) override {
    machine.addCoin(coin);
    cout << "Inserted Coin : " << static_cast<int>(coin) << endl;
  }

  void selectCode(VendingMachine &machine, int code) override {
    ItemShelf *shelf = machine.inventory.getShelf(code);
    if (shelf == nullptr) {
      cout << "Invalid Code\n";
      return;
    }
    machine.setSelectedCode(code);
    cout << "Selected Product Code : " << code << endl;
  }

  void dispenseProduct(VendingMachine &machine) override {
    int code = machine.getSelectedCode();
    if (code == -1) {
      cout << "No Product Selected\n";
      return;
    }

    ItemShelf *shelf = machine.inventory.getShelf(code);
    if (shelf == nullptr) {
      cout << "Invalid Shelf\n";
      machine.resetSelection();
      return;
    }
    if (shelf->isEmpty()) {
      cout << "Out Of Stock\n";
      machine.resetSelection();
      return;
    }

    Item *item = shelf->getItem();
    int balance = machine.getBalance();
    if (balance < item->getPrice()) {
      cout << "Insufficient Balance\n";
      cout << "Price : " << item->getPrice() << endl;
      cout << "Paid : " << balance << endl;
      return;
    }

    machine.changeState(StateType::DISPENSE);
    cout << "\nDispensing Product...\n";
    switch (item->getType()) {
    case ItemType::COKE:
      cout << "COKE\n";
      break;
    case ItemType::PEPSI:
      cout << "PEPSI\n";
      break;
    case ItemType::JUICE:
      cout << "JUICE\n";
      break;
    case ItemType::SODA:
      cout << "SODA\n";
      break;
    }

    int change = balance - item->getPrice();
    shelf->removeItem();
    cout << "Change Returned : " << change << endl;
    machine.clearPayment();
    machine.changeState(StateType::IDLE);
    cout << "Machine Back To Idle\n";
  }

  void returnCoins(VendingMachine &machine) override {
    cout << "Change Returned : " << machine.getBalance() << endl;
    machine.clearPayment();
    machine.changeState(StateType::IDLE);
  }
};

class DispenseState : public VendingMachineState {
public:
  string getStateName() const override { return "DISPENSE"; }

  void insertCoin(VendingMachine &, Coin coin) override {
    cout << "Please wait while dispensing. Coin Returned : "
         << static_cast<int>(coin) << endl;
  }

  void selectCode(VendingMachine &, int) override {
    cout << "Please wait while dispensing\n";
  }

  void dispenseProduct(VendingMachine &) override {
    cout << "Already Dispensing\n";
  }

  void returnCoins(VendingMachine &) override {
    cout << "Cannot Return Coins While Dispensing\n";
  }
};

void VendingMachine::changeState(StateType state) {
  switch (state) {
  case StateType::IDLE:
    setState(unique_ptr<VendingMachineState>(new IdleState()));
    break;
  case StateType::HAS_MONEY:
    setState(unique_ptr<VendingMachineState>(new HasMoneyState()));
    break;
  case StateType::SELECTION:
    setState(unique_ptr<VendingMachineState>(new SelectionState()));
    break;
  case StateType::DISPENSE:
    setState(unique_ptr<VendingMachineState>(new DispenseState()));
    break;
  }
}

VendingMachine::VendingMachine()
    : curstate(unique_ptr<VendingMachineState>(new IdleState())) {}

int main() {
  VendingMachine vm;
  vm.getInventory().addShelf(
      unique_ptr<ItemShelf>(new ItemShelf(101)));
  vm.getInventory().getShelf(101)->addItem(
      unique_ptr<Item>(new Item(ItemType::COKE, 10)));
  vm.getInventory().getShelf(101)->addItem(
      unique_ptr<Item>(new Item(ItemType::COKE, 10)));
  vm.getInventory().addShelf(
      unique_ptr<ItemShelf>(new ItemShelf(102)));
  vm.getInventory().getShelf(102)->addItem(
      unique_ptr<Item>(new Item(ItemType::PEPSI, 20)));

  vm.displayInventory();
  vm.insertCoin(Coin::TEN);
  vm.insertCoin(Coin::FIVE);
  cout << "\nBalance = " << vm.getBalance() << endl;
  vm.selectCode(101);
  vm.dispenseProduct();
  vm.displayInventory();

  vm.insertCoin(Coin::TEN);
  vm.insertCoin(Coin::FIVE);
  cout << "\nBalance = " << vm.getBalance() << endl;
  vm.selectCode(101);
  vm.dispenseProduct();
  vm.displayInventory();
  return 0;
}
