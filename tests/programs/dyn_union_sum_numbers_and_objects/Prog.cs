using System;

class Box
{
    public dynamic value;
    public Box next;

    public Box(dynamic value, Box next)
    {
        this.value = value;
        this.next = next;
    }
}

class Coin
{
    public int cents;

    public Coin(int cents)
    {
        this.cents = cents;
    }

    public int value()
    {
        return cents;
    }
}

class Bill
{
    public int dollars;

    public Bill(int dollars)
    {
        this.dollars = dollars;
    }

    public int value()
    {
        return dollars * 100;
    }
}

public class Prog
{
    static int worth(dynamic v)
    {
        return v is int ? v : v.value();
    }

    public static void run()
    {
        Box wallet = new Box(25, new Box(new Coin(10), new Box(new Bill(5), new Box(3, null))));
        int total = 0;
        while (wallet != null)
        {
            total += worth(wallet.value);
            wallet = wallet.next;
        }
        Console.WriteLine(total);
        Console.WriteLine(worth(new Bill(2)) - worth(new Coin(1)) - worth(4));
    }
}
