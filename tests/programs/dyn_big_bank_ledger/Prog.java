class Account {
    String id;
    int balance = 0;
    int changes = 0;
    Account next = null;

    Account(String id) {
        this.id = id;
    }
}

class Transfer {
    Account from;
    Account to;

    Transfer(Account from, Account to) {
        this.from = from;
        this.to = to;
    }
}

class Txn {
    int amount;
    Object memo;
    Txn next = null;

    Txn(int amount, Object memo) {
        this.amount = amount;
        this.memo = memo;
    }
}

class Bank {
    Account accounts = null;
    Txn first = null;
    Txn last = null;
    int rejected = 0;

    Account open(String id) {
        Account a = new Account(id);
        a.next = accounts;
        accounts = a;
        return a;
    }

    Account find(String id) {
        for (Account a = accounts; a != null; a = a.next) {
            if (a.id.equals(id)) {
                return a;
            }
        }
        return null;
    }

    Bank record(int amount, Object memo) {
        Txn t = new Txn(amount, memo);
        if (last == null) {
            first = t;
        } else {
            last.next = t;
        }
        last = t;
        return this;
    }

    String apply(Txn t) {
        int amount = t.amount;
        Object memo = t.memo;
        if (memo == null) {
            int paid = 0;
            for (Account a = accounts; a != null; a = a.next) {
                int interest = a.balance * amount / 100;
                a.balance += interest;
                a.changes++;
                paid += interest;
            }
            return "interest " + amount + "% paid " + paid;
        }
        if (memo instanceof Transfer) {
            Transfer move = (Transfer) memo;
            if (move.from.balance < amount) {
                rejected++;
                return "rejected transfer of " + amount + " from " + move.from.id;
            }
            move.from.balance -= amount;
            move.to.balance += amount;
            move.from.changes++;
            move.to.changes++;
            return "moved " + amount + " " + move.from.id + "->" + move.to.id;
        }
        String id = (String) memo;
        Account a = find(id);
        if (a == null) {
            rejected++;
            return "no account " + id;
        }
        if (a.balance + amount < 0) {
            rejected++;
            return "rejected withdrawal of " + -amount + " from " + id;
        }
        a.balance += amount;
        a.changes++;
        return (amount < 0 ? "withdrew " + -amount : "deposited " + amount) + " " + id;
    }

    void settle() {
        for (Txn t = first; t != null; t = t.next) {
            System.out.println(apply(t));
        }
        first = null;
        last = null;
    }

    String statement() {
        String out = "";
        for (Account a = accounts; a != null; a = a.next) {
            out = out + a.id + "=" + a.balance + "(" + a.changes + ") ";
        }
        return out + "rejected " + rejected;
    }
}

public class Prog {
    public static void run() {
        Bank bank = new Bank();
        Account ann = bank.open("ann");
        Account bob = bank.open("bob");
        bank.open("cy");
        bank.record(500, "ann").record(200, "bob").record(-50, "ann").record(-300, "bob");
        bank.record(150, new Transfer(ann, bob)).record(900, new Transfer(bob, ann)).record(10, null);
        bank.record(25, "dee").record(40, new Transfer(bob, bank.find("cy")));
        bank.settle();
        System.out.println(bank.statement());
        bank.record(-1000, "cy").record(5, null);
        bank.settle();
        System.out.println(bank.statement());
    }
}
