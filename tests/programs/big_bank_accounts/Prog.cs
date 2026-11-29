using System;

abstract class Account
{
    public string id;
    protected int balance;
    public string history = "";

    public Account(string id, int opening)
    {
        this.id = id;
        balance = opening;
    }

    public void deposit(int amount)
    {
        balance += amount;
        note("+" + amount);
    }

    protected void note(string entry)
    {
        history = history + (history == "" ? "" : ",") + entry;
    }

    public int getBalance()
    {
        return balance;
    }

    public abstract bool withdraw(int amount);

    public abstract void monthEnd();

    public abstract string kind();

    public string summary()
    {
        return kind() + " " + id + ": " + balance + " [" + history + "]";
    }
}

class Checking : Account
{
    private int overdraft;
    private int fee;

    public Checking(string id, int opening, int overdraft, int fee) : base(id, opening)
    {
        this.overdraft = overdraft;
        this.fee = fee;
    }

    public override bool withdraw(int amount)
    {
        if (balance - amount < -overdraft)
        {
            note("x" + amount);
            return false;
        }
        balance -= amount;
        note("-" + amount);
        return true;
    }

    public override void monthEnd()
    {
        if (balance < 0)
        {
            balance -= fee;
            note("fee" + fee);
        }
    }

    public override string kind()
    {
        return "checking";
    }
}

class Savings : Account
{
    private int rate;
    private int withdrawals = 0;
    private int limit;

    public Savings(string id, int opening, int rate, int limit) : base(id, opening)
    {
        this.rate = rate;
        this.limit = limit;
    }

    public override bool withdraw(int amount)
    {
        if (withdrawals >= limit || amount > balance)
        {
            note("x" + amount);
            return false;
        }
        withdrawals++;
        balance -= amount;
        note("-" + amount);
        return true;
    }

    public override void monthEnd()
    {
        int interest = balance * rate / 100;
        balance += interest;
        withdrawals = 0;
        if (interest > 0)
        {
            note("int" + interest);
        }
    }

    public override string kind()
    {
        return "savings";
    }
}

class AccountList
{
    public Account account;
    public AccountList next;

    public AccountList(Account account, AccountList next)
    {
        this.account = account;
        this.next = next;
    }
}

class Bank
{
    public AccountList accounts = null;
    public int failed = 0;

    public Account open(Account a)
    {
        accounts = new AccountList(a, accounts);
        return a;
    }

    public void transfer(Account from, Account to, int amount)
    {
        if (from.withdraw(amount))
        {
            to.deposit(amount);
        }
        else
        {
            failed++;
        }
    }

    public int monthEnd()
    {
        int total = 0;
        AccountList at = accounts;
        while (at != null)
        {
            at.account.monthEnd();
            total += at.account.getBalance();
            at = at.next;
        }
        return total;
    }

    public void report()
    {
        AccountList at = accounts;
        while (at != null)
        {
            Console.WriteLine("  " + at.account.summary());
            at = at.next;
        }
    }
}

public class Prog
{
    public static void run()
    {
        Bank bank = new Bank();
        Account ann = bank.open(new Checking("ann", 100, 50, 7));
        Account nest = bank.open(new Savings("nest", 1000, 2, 2));
        Account bob = bank.open(new Checking("bob", 20, 0, 5));
        for (int month = 1; month <= 3; month++)
        {
            ann.withdraw(60 * month);
            bank.transfer(nest, ann, 40);
            bank.transfer(nest, bob, 25 * month);
            bank.transfer(nest, ann, 10);
            bob.withdraw(30);
            if (month == 2)
            {
                ann.deposit(200);
            }
            Console.WriteLine("month " + month + " total " + bank.monthEnd() + ", failed " + bank.failed);
        }
        bank.report();
    }
}
