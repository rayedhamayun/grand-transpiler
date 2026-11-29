using System;

class SumOf
{
    public string a;
    public string b;

    public SumOf(string a, string b)
    {
        this.a = a;
        this.b = b;
    }
}

class Product
{
    public string a;
    public string b;

    public Product(string a, string b)
    {
        this.a = a;
        this.b = b;
    }
}

class Join
{
    public string a;
    public string b;
    public string sep;

    public Join(string a, string b, string sep)
    {
        this.a = a;
        this.b = b;
        this.sep = sep;
    }
}

class Cell
{
    public string name;
    public dynamic content;
    public Cell next;

    public Cell(string name, dynamic content, Cell next)
    {
        this.name = name;
        this.content = content;
        this.next = next;
    }
}

class Sheet
{
    public Cell first = null;
    public int evaluations = 0;

    public Cell find(string name)
    {
        Cell c = first;
        while (c != null)
        {
            if (c.name == name)
            {
                return c;
            }
            c = c.next;
        }
        return null;
    }

    public void set(string name, dynamic content)
    {
        Cell c = find(name);
        if (c != null)
        {
            c.content = content;
        }
        else
        {
            first = new Cell(name, content, first);
        }
    }

    public dynamic value(string name)
    {
        Cell c = find(name);
        if (c == null)
        {
            return 0;
        }
        evaluations++;
        dynamic v = c.content;
        if (v is SumOf)
        {
            return value(v.a) + value(v.b);
        }
        if (v is Product)
        {
            return value(v.a) * value(v.b);
        }
        if (v is Join)
        {
            return "" + value(v.a) + v.sep + value(v.b);
        }
        return v;
    }

    public string show(string name)
    {
        dynamic v = value(name);
        return name + "=" + (v is int ? "#" + v : "'" + v + "'");
    }

    public int formulas()
    {
        int n = 0;
        Cell c = first;
        while (c != null)
        {
            dynamic v = c.content;
            if (v is SumOf || v is Product || v is Join)
            {
                n++;
            }
            c = c.next;
        }
        return n;
    }
}

public class Prog
{
    public static void run()
    {
        Sheet s = new Sheet();
        s.set("a", 4);
        s.set("b", 5);
        s.set("c", new SumOf("a", "b"));
        s.set("d", new Product("c", "c"));
        s.set("title", "total");
        s.set("e", new Join("title", "d", ": "));
        s.set("f", new SumOf("title", "a"));
        Console.WriteLine(s.show("a") + " " + s.show("b") + " " + s.show("c"));
        Console.WriteLine(s.show("d") + " " + s.show("e") + " " + s.show("f"));
        Console.WriteLine(s.show("missing") + " " + s.formulas() + " " + s.evaluations);
        s.set("a", 10);
        Console.WriteLine(s.show("c") + " " + s.show("d") + " " + s.show("e"));
        s.set("b", "x");
        s.set("d", 7);
        Console.WriteLine(s.show("c") + " " + s.show("e") + " " + s.formulas());
    }
}
