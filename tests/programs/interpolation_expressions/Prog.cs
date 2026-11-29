using System;

class Order
{
    public string item;
    public int qty;
    public int price;

    public Order(string item, int qty, int price)
    {
        this.item = item;
        this.qty = qty;
        this.price = price;
    }

    public int total()
    {
        return qty * price;
    }
}

public class Prog
{
    static string plural(int n, string word)
    {
        return $"{n} {word}{(n == 1 ? "" : "s")}";
    }

    public static void run()
    {
        Order o = new Order("lamp", 3, 20);
        Console.WriteLine($"{plural(o.qty, o.item)} at {o.price} = {o.total()}");
        Console.WriteLine($"{plural(1, "box")}, {plural(0, "box")}, {plural(2, "cat")}");
        int tax = o.total() * 13 / 100;
        Console.WriteLine($"tax {tax}, total {o.total() + tax}{(o.total() > 50 ? " (free shipping)" : "")}");
        string rows = "";
        for (int i = 1; i <= 3; i++)
        {
            rows = rows + $"[{i}:{i * i}]";
        }
        Console.WriteLine($"rows {rows} end");
    }
}
