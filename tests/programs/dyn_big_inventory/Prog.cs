using System;

class Item
{
    public string name;
    public dynamic qty;
    public dynamic price;
    public dynamic note = null;
    public Item next = null;

    public Item(string name, dynamic qty, dynamic price)
    {
        this.name = name;
        this.qty = qty;
        this.price = price;
    }
}

class Order
{
    public string name;
    public dynamic amount;
    public Order next;

    public Order(string name, dynamic amount, Order next)
    {
        this.name = name;
        this.amount = amount;
        this.next = next;
    }
}

class Inventory
{
    public Item head = null;
    public int count = 0;

    public Item add(string name, dynamic qty, dynamic price)
    {
        Item item = new Item(name, qty, price);
        item.next = head;
        head = item;
        count++;
        return item;
    }

    public dynamic find(string name)
    {
        Item i = head;
        while (i != null)
        {
            if (i.name == name)
            {
                return i;
            }
            i = i.next;
        }
        return null;
    }

    public dynamic sell(string name, dynamic amount)
    {
        dynamic item = find(name);
        if (item == null)
        {
            return "unknown item " + name;
        }
        if (item.qty < amount)
        {
            return "only " + item.qty + " " + name + " left";
        }
        item.qty -= amount;
        return amount * item.price;
    }

    public void restock(string name, dynamic amount)
    {
        dynamic item = find(name);
        if (item != null)
        {
            item.qty += amount;
            item.note = "restocked " + amount;
        }
    }

    public int value()
    {
        int total = 0;
        Item i = head;
        while (i != null)
        {
            total += i.qty * i.price;
            i = i.next;
        }
        return total;
    }

    public string report()
    {
        string out_ = "";
        Item i = head;
        while (i != null)
        {
            out_ = out_ + i.name + ":" + i.qty + (i.note == null ? "" : " (" + i.note + ")") + "; ";
            i = i.next;
        }
        return out_;
    }

    public string lowStock(dynamic limit)
    {
        string out_ = "";
        Item i = head;
        while (i != null)
        {
            if (i.qty < limit)
            {
                out_ = out_ + i.name + " ";
            }
            i = i.next;
        }
        return out_ == "" ? "none" : out_;
    }
}

public class Prog
{
    static string receipt(dynamic r)
    {
        return r is int ? "paid " + r : "error: " + r;
    }

    public static void run()
    {
        Inventory inv = new Inventory();
        inv.add("apple", 10, 3);
        inv.add("pear", 4, 5);
        inv.add("fig", 0, 12);
        Console.WriteLine(inv.report());
        Console.WriteLine(receipt(inv.sell("apple", 3)));
        Console.WriteLine(receipt(inv.sell("pear", 9)));
        Console.WriteLine(receipt(inv.sell("kiwi", 1)));
        inv.restock("fig", 6);
        Console.WriteLine(receipt(inv.sell("fig", 2)));
        Console.WriteLine(inv.report());
        Console.WriteLine(inv.value() + " " + inv.lowStock(5));
        Order orders = new Order("apple", 2, new Order("fig", 5, new Order("pear", 4, new Order("plum", 1, new Order("apple", 1, null)))));
        int revenue = 0;
        int failures = 0;
        while (orders != null)
        {
            dynamic r = inv.sell(orders.name, orders.amount);
            if (r is int)
            {
                revenue += r;
            }
            else
            {
                failures++;
                Console.WriteLine("  " + r);
            }
            orders = orders.next;
        }
        Console.WriteLine(revenue + " revenue, " + failures + " failed");
        Console.WriteLine(inv.report() + inv.lowStock(1));
    }
}
