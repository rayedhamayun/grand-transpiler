using System;

class Account
{
    public string owner;
    public int balance;

    public Account(string owner, int balance)
    {
        this.owner = owner;
        this.balance = balance;
    }
}

class Savings : Account
{
    public int rate;

    public Savings(string owner, int balance, int rate) : base(owner, balance)
    {
        this.rate = rate;
    }
}

public class Prog
{
    static string yearly(dynamic a)
    {
        return a.owner + " earns " + (a.balance * a.rate / 100);
    }

    public static void run()
    {
        dynamic s = new Savings("ann", 2000, 5);
        Console.WriteLine(yearly(s));
        s.balance = s.balance + 1000;
        s.rate++;
        Console.WriteLine(yearly(s));
        Console.WriteLine(s.owner.Length + s.rate);
    }
}
