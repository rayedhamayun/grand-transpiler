using System;

class Coupon
{
    public int percent;
    public int minimum;

    public Coupon(int percent, int minimum)
    {
        this.percent = percent;
        this.minimum = minimum;
    }
}

class Line
{
    public string product;
    public int price;
    public int qty;
    public Line next;

    public Line(string product, int price, int qty, Line next)
    {
        this.product = product;
        this.price = price;
        this.qty = qty;
        this.next = next;
    }
}

class Cart
{
    public Line first = null;
    public int items = 0;

    public Cart add(string product, int price, int qty)
    {
        Line line = first;
        while (line != null)
        {
            if (line.product == product)
            {
                line.qty += qty;
                items += qty;
                return this;
            }
            line = line.next;
        }
        first = new Line(product, price, qty, first);
        items += qty;
        return this;
    }

    public int subtotal()
    {
        int total = 0;
        Line line = first;
        while (line != null)
        {
            total += line.price * line.qty;
            line = line.next;
        }
        return total;
    }

    public int discountFor(dynamic d)
    {
        int sub = subtotal();
        if (d == null)
        {
            return 0;
        }
        if (d is int)
        {
            return d > sub ? sub : d;
        }
        if (d is string)
        {
            if (d == "HALF")
            {
                return sub / 2;
            }
            if (d == "TENOFF")
            {
                return 10;
            }
            return 0;
        }
        return sub >= d.minimum ? sub * d.percent / 100 : 0;
    }

    public int total(dynamic d)
    {
        int t = subtotal() - discountFor(d);
        return t + t * 13 / 100;
    }
}

public class Prog
{
    static string describe(dynamic d)
    {
        if (d == null)
        {
            return "no discount";
        }
        if (d is int)
        {
            return d + " off";
        }
        if (d is string)
        {
            return "code " + d;
        }
        return d.percent + "% over " + d.minimum;
    }

    static dynamic pick(int i)
    {
        if (i == 1)
        {
            return 15;
        }
        if (i == 2)
        {
            return "HALF";
        }
        if (i == 3)
        {
            return "TENOFF";
        }
        if (i == 4)
        {
            return "BOGUS";
        }
        if (i == 5)
        {
            return new Coupon(20, 50);
        }
        if (i == 6)
        {
            return new Coupon(50, 1000);
        }
        if (i == 7)
        {
            return 999;
        }
        return null;
    }

    public static void run()
    {
        Cart cart = new Cart();
        cart.add("pen", 3, 4).add("book", 25, 2).add("pen", 3, 1).add("bag", 40, 1);
        Console.WriteLine(cart.items + " items, subtotal " + cart.subtotal());
        for (int i = 0; i < 8; i++)
        {
            dynamic d = pick(i);
            Console.WriteLine(describe(d) + " -> " + cart.total(d));
        }
        Cart small = new Cart().add("gum", 1, 3);
        Console.WriteLine(describe(pick(5)) + " on gum -> " + small.total(pick(5)) + ", " + small.total(pick(7)));
    }
}
