using System;

class Account
{
    public int balance;
    public int failures = 0;

    public Account(int opening)
    {
        balance = opening;
    }

    public void Deposit(int amount)
    {
        balance += amount;
    }

    public bool Withdraw(int amount)
    {
        if (amount > balance)
        {
            failures++;
            return false;
        }
        balance -= amount;
        return true;
    }
}

public static class BankAccount
{
    public static int Simulate(int rounds, int amount)
    {
        Account account = new Account(10);
        for (int i = 1; i <= rounds; i++)
        {
            account.Deposit(i);
            account.Withdraw(amount);
        }
        return account.balance * 100 + account.failures;
    }
}
