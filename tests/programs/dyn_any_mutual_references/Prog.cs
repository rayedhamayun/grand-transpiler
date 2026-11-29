using System;

class Partner
{
    public string name;
    public dynamic other = null;

    public Partner(string name)
    {
        this.name = name;
    }

    public void pair(dynamic p)
    {
        other = p;
        p.other = this;
    }

    public string describe()
    {
        return name + " & " + (other == null ? "nobody" : other.name);
    }
}

public class Prog
{
    public static void run()
    {
        Partner a = new Partner("ann");
        Partner b = new Partner("bob");
        Console.WriteLine(a.describe());
        a.pair(b);
        Console.WriteLine(a.describe());
        Console.WriteLine(b.describe());
        Console.WriteLine(a.other.other.other.name);
    }
}
