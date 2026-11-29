using System;

class Formatter
{
    public string open;
    public string close;

    public Formatter(string open, string close)
    {
        this.open = open;
        this.close = close;
    }

    public string wrap(string s)
    {
        return open + s + close;
    }
}

class Report
{
    public dynamic helper;
    public int lines = 0;

    public Report(dynamic helper)
    {
        this.helper = helper;
    }

    public string line(int x)
    {
        lines++;
        return helper.wrap("" + x) + " " + lines;
    }
}

public class Prog
{
    public static void run()
    {
        Report r = new Report(new Formatter("[", "]"));
        Console.WriteLine(r.line(4));
        Console.WriteLine(r.line(5));
        r.helper = new Formatter("<", ">");
        Console.WriteLine(r.line(6));
        Console.WriteLine(r.helper.open + r.helper.wrap("x"));
    }
}
