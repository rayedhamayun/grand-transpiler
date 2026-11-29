using System;

class Account
{
    public string id;
    public int balance = 0;
    public int changes = 0;
    public Account next = null;

    public Account(string id)
    {
        this.id = id;
    }
}

class Transfer
{
    public Account from;
    public Account to;

    public Transfer(Account from, Account to)
    {
        this.from = from;
        this.to = to;
    }
}

class Txn
{
    public dynamic amount;
    public dynamic memo;
    public Txn next = null;

    public Txn(dynamic amount, dynamic memo)
    {
        this.amount = amount;
        this.memo = memo;
    }
}

class Bank
{
    public Account accounts = null;
    public Txn first = null;
    public Txn last = null;
    public int rejected = 0;

    public Account open(string id)
    {
        Account a = new Account(id);
        a.next = accounts;
        accounts = a;
        return a;
    }

    public Account find(string id)
    {
        Account a = accounts;
        while (a != null)
        {
            if (a.id == id)
            {
                return a;
            }
            a = a.next;
        }
        return null;
    }

    public Bank record(dynamic amount, dynamic memo)
    {
        Txn t = new Txn(amount, memo);
        if (last == null)
        {
            first = t;
        }
        else
        {
            last.next = t;
        }
        last = t;
        return this;
    }

    public string apply(Txn t)
    {
        dynamic amount = t.amount;
        dynamic memo = t.memo;
        if (memo == null)
        {
            Account acct = accounts;
            int paid = 0;
            while (acct != null)
            {
                int interest = acct.balance * amount / 100;
                acct.balance += interest;
                acct.changes++;
                paid += interest;
                acct = acct.next;
            }
            return "interest " + amount + "% paid " + paid;
        }
        if (memo is Transfer)
        {
            if (memo.from.balance < amount)
            {
                rejected++;
                return "rejected transfer of " + amount + " from " + memo.from.id;
            }
            memo.from.balance -= amount;
            memo.to.balance += amount;
            memo.from.changes++;
            memo.to.changes++;
            return "moved " + amount + " " + memo.from.id + "->" + memo.to.id;
        }
        Account a = find(memo);
        if (a == null)
        {
            rejected++;
            return "no account " + memo;
        }
        if (a.balance + amount < 0)
        {
            rejected++;
            return "rejected withdrawal of " + -amount + " from " + memo;
        }
        a.balance += amount;
        a.changes++;
        return (amount < 0 ? "withdrew " + -amount : "deposited " + amount) + " " + memo;
    }

    public void settle()
    {
        Txn t = first;
        while (t != null)
        {
            Console.WriteLine(apply(t));
            t = t.next;
        }
        first = null;
        last = null;
    }

    public string statement()
    {
        string out_ = "";
        Account a = accounts;
        while (a != null)
        {
            out_ = out_ + a.id + "=" + a.balance + "(" + a.changes + ") ";
            a = a.next;
        }
        return out_ + "rejected " + rejected;
    }
}

public class Prog
{
    public static void run()
    {
        Bank bank = new Bank();
        Account ann = bank.open("ann");
        Account bob = bank.open("bob");
        bank.open("cy");
        bank.record(500, "ann").record(200, "bob").record(-50, "ann").record(-300, "bob");
        bank.record(150, new Transfer(ann, bob)).record(900, new Transfer(bob, ann)).record(10, null);
        bank.record(25, "dee").record(40, new Transfer(bob, bank.find("cy")));
        bank.settle();
        Console.WriteLine(bank.statement());
        bank.record(-1000, "cy").record(5, null);
        bank.settle();
        Console.WriteLine(bank.statement());
    }
}
