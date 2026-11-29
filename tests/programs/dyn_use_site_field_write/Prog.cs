using System;

class Account
{
    public int balance = 0;
    public string owner = "";
}

public class Prog
{
    public static void open(dynamic account, string who)
    {
        account.owner = who;
        account.balance = 100;
    }

    public static void run()
    {
        Account a = new Account();
        a.owner = "kim";
        Console.WriteLine(a.owner + " " + a.balance);
    }
}
