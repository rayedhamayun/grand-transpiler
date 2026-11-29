abstract class Account {
    String id;
    protected int balance;
    String history = "";

    Account(String id, int opening) {
        this.id = id;
        balance = opening;
    }

    void deposit(int amount) {
        balance += amount;
        note("+" + amount);
    }

    protected void note(String entry) {
        history = history + (history.equals("") ? "" : ",") + entry;
    }

    int getBalance() {
        return balance;
    }

    abstract boolean withdraw(int amount);

    abstract void monthEnd();

    abstract String kind();

    String summary() {
        return kind() + " " + id + ": " + balance + " [" + history + "]";
    }
}

class Checking extends Account {
    private int overdraft;
    private int fee;

    Checking(String id, int opening, int overdraft, int fee) {
        super(id, opening);
        this.overdraft = overdraft;
        this.fee = fee;
    }

    @Override
    boolean withdraw(int amount) {
        if (balance - amount < -overdraft) {
            note("x" + amount);
            return false;
        }
        balance -= amount;
        note("-" + amount);
        return true;
    }

    @Override
    void monthEnd() {
        if (balance < 0) {
            balance -= fee;
            note("fee" + fee);
        }
    }

    @Override
    String kind() {
        return "checking";
    }
}

class Savings extends Account {
    private int rate;
    private int withdrawals = 0;
    private int limit;

    Savings(String id, int opening, int rate, int limit) {
        super(id, opening);
        this.rate = rate;
        this.limit = limit;
    }

    @Override
    boolean withdraw(int amount) {
        if (withdrawals >= limit || amount > balance) {
            note("x" + amount);
            return false;
        }
        withdrawals++;
        balance -= amount;
        note("-" + amount);
        return true;
    }

    @Override
    void monthEnd() {
        int interest = balance * rate / 100;
        balance += interest;
        withdrawals = 0;
        if (interest > 0) {
            note("int" + interest);
        }
    }

    @Override
    String kind() {
        return "savings";
    }
}

class AccountList {
    Account account;
    AccountList next;

    AccountList(Account account, AccountList next) {
        this.account = account;
        this.next = next;
    }
}

class Bank {
    AccountList accounts = null;
    int failed = 0;

    Account open(Account a) {
        accounts = new AccountList(a, accounts);
        return a;
    }

    void transfer(Account from, Account to, int amount) {
        if (from.withdraw(amount)) {
            to.deposit(amount);
        } else {
            failed++;
        }
    }

    int monthEnd() {
        int total = 0;
        for (AccountList at = accounts; at != null; at = at.next) {
            at.account.monthEnd();
            total += at.account.getBalance();
        }
        return total;
    }

    void report() {
        for (AccountList at = accounts; at != null; at = at.next) {
            System.out.println("  " + at.account.summary());
        }
    }
}

public class Prog {
    public static void run() {
        Bank bank = new Bank();
        Account ann = bank.open(new Checking("ann", 100, 50, 7));
        Account nest = bank.open(new Savings("nest", 1000, 2, 2));
        Account bob = bank.open(new Checking("bob", 20, 0, 5));
        for (int month = 1; month <= 3; month++) {
            ann.withdraw(60 * month);
            bank.transfer(nest, ann, 40);
            bank.transfer(nest, bob, 25 * month);
            bank.transfer(nest, ann, 10);
            bob.withdraw(30);
            if (month == 2) {
                ann.deposit(200);
            }
            System.out.println("month " + month + " total " + bank.monthEnd() + ", failed " + bank.failed);
        }
        bank.report();
    }
}
