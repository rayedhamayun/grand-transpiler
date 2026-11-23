using System;

class Ticket
{
    private static int issued = 0;
    public const int Limit = 3;
    private readonly int number;
    private string holder;

    private Ticket(string holder)
    {
        issued++;
        number = issued;
        this.holder = holder;
    }

    public static Ticket Issue(string holder) => issued < Limit ? new Ticket(holder) : null;

    public static int Remaining() => Limit - issued;

    public string Describe()
    {
        return holder + " #" + number + (number == Limit ? " (last)" : "");
    }
}

static class Geometry
{
    public static int Square(int x) => x * x;

    public static int Distance2(int x1, int y1, int x2, int y2)
    {
        return Square(x2 - x1) + Square(y2 - y1);
    }
}

public class Prog
{
    private int total;
    public int Count { get; set; }
    public static int Runs { get; private set; }

    public Prog(int start)
    {
        total = start;
    }

    public void Add(int amount)
    {
        total += amount;
        Count++;
    }

    public int Total() => total;

    public static void run()
    {
        Runs++;
        Ticket a = Ticket.Issue("ann");
        Ticket b = Ticket.Issue("bob");
        Ticket c = Ticket.Issue("cy");
        Ticket d = Ticket.Issue("dee");
        Console.WriteLine(a.Describe());
        Console.WriteLine(b.Describe());
        Console.WriteLine(c.Describe());
        Console.WriteLine(d == null ? "sold out" : d.Describe());
        Console.WriteLine(Ticket.Remaining());
        Console.WriteLine(Geometry.Distance2(1, 2, 4, 6));
        Prog p = new Prog(5);
        p.Add(Geometry.Square(3));
        Console.WriteLine(p.Total() + " " + Runs + " " + p.Count);
    }
}
