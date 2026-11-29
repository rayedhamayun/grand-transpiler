using System;

class Ticket
{
    public static int nextId = 1;
    public static int issued = 0;
    public int id;
    public string kind;

    private Ticket(string kind)
    {
        id = Ticket.nextId;
        Ticket.nextId += kind == "vip" ? 10 : 1;
        Ticket.issued++;
        this.kind = kind;
    }

    public static Ticket regular()
    {
        return new Ticket("regular");
    }

    public static Ticket vip()
    {
        return new Ticket("vip");
    }

    public string label()
    {
        return kind + "#" + id;
    }
}

class Counter
{
    public static int total = 0;
    public int count = 0;

    public Counter hit()
    {
        count++;
        Counter.total++;
        return this;
    }
}

public class Prog
{
    public static void run()
    {
        Ticket a = Ticket.regular();
        Ticket b = Ticket.vip();
        Ticket c = Ticket.regular();
        Console.WriteLine(a.label() + " " + b.label() + " " + c.label() + " issued " + Ticket.issued);
        Counter x = new Counter().hit().hit();
        Counter y = new Counter().hit();
        y.hit().hit();
        Console.WriteLine(x.count + " " + y.count + " " + Counter.total);
        Counter.total = 100;
        x.hit();
        Console.WriteLine(Counter.total + " " + Ticket.nextId);
    }
}
