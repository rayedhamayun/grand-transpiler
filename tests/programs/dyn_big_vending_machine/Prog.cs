using System;

class Refund
{
    public string reason;

    public Refund(string reason)
    {
        this.reason = reason;
    }
}

class Product
{
    public string name;
    public int price;
    public int count;
    public Product next;

    public Product(string name, int price, int count, Product next)
    {
        this.name = name;
        this.price = price;
        this.count = count;
        this.next = next;
    }
}

class Machine
{
    public int credit = 0;
    public int sales = 0;
    public Product products = null;

    public void stock(string name, int price, int count)
    {
        products = new Product(name, price, count, products);
    }

    public Product slot(string name)
    {
        Product p = products;
        while (p != null)
        {
            if (p.name == name)
            {
                return p;
            }
            p = p.next;
        }
        return null;
    }

    public string insert(dynamic input)
    {
        if (input is int)
        {
            if (input != 5 && input != 10 && input != 25)
            {
                return "rejected coin " + input;
            }
            credit += input;
            return "credit " + credit;
        }
        if (input is Refund)
        {
            int back = credit;
            credit = 0;
            return "refund " + back + " (" + input.reason + ")";
        }
        if (input == "cancel")
        {
            return insert(new Refund("cancelled"));
        }
        Product p = slot(input);
        if (p == null)
        {
            return "no product " + input;
        }
        if (p.count == 0)
        {
            return input + " sold out";
        }
        if (credit < p.price)
        {
            return "need " + (p.price - credit) + " more for " + input;
        }
        credit -= p.price;
        p.count--;
        sales++;
        return "vend " + input + ", change " + credit;
    }
}

public class Prog
{
    static dynamic input(int i)
    {
        if (i == 0 || i == 1 || i == 7)
        {
            return 25;
        }
        if (i == 2 || i == 13)
        {
            return "cola";
        }
        if (i == 3)
        {
            return 3;
        }
        if (i == 4 || i == 11)
        {
            return 10;
        }
        if (i == 5 || i == 8)
        {
            return "chips";
        }
        if (i == 6)
        {
            return "gum";
        }
        if (i == 9)
        {
            return 5;
        }
        if (i == 10)
        {
            return "cancel";
        }
        if (i == 12)
        {
            return new Refund("door opened");
        }
        return "water";
    }

    static string describe(dynamic v)
    {
        if (v is int)
        {
            return "coin " + v;
        }
        if (v is string)
        {
            return "press " + v;
        }
        return "refund request";
    }

    public static void run()
    {
        Machine m = new Machine();
        m.stock("gum", 15, 0);
        m.stock("chips", 35, 2);
        m.stock("cola", 50, 1);
        for (int i = 0; i < 15; i++)
        {
            dynamic v = input(i);
            Console.WriteLine(describe(v) + " -> " + m.insert(v));
        }
        Console.WriteLine(m.sales + " sales, credit " + m.credit);
    }
}
