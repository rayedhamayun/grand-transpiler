using System;

class Ticket
{
    public static dynamic issued = 0;
    public int id;

    public Ticket()
    {
        Ticket.issued = Ticket.issued + 1;
        id = Ticket.issued;
    }
}

public class Prog
{
    public static void run()
    {
        Ticket a = new Ticket();
        Ticket b = new Ticket();
        Ticket c = new Ticket();
        Console.WriteLine(a.id + " " + b.id + " " + c.id);
        Console.WriteLine(Ticket.issued);
    }
}
