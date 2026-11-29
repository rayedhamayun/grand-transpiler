using System;

abstract class Report
{
    protected int lines = 0;

    public abstract string title();

    public abstract string row(int i);

    public virtual int rows()
    {
        return 3;
    }

    public string render()
    {
        string out_ = "== " + title() + " ==";
        for (int i = 1; i <= rows(); i++)
        {
            out_ = out_ + " | " + row(i);
            lines++;
        }
        return out_ + " (" + lines + " lines)";
    }
}

class Squares : Report
{
    public override string title()
    {
        return "squares";
    }

    public override string row(int i)
    {
        return i + "^2=" + i * i;
    }
}

class Countdown : Report
{
    private int from;

    public Countdown(int from)
    {
        this.from = from;
    }

    public override string title()
    {
        return "countdown from " + from;
    }

    public override string row(int i)
    {
        return "" + (from - i + 1);
    }

    public override int rows()
    {
        return from;
    }
}

public class Prog
{
    public static void run()
    {
        Squares s = new Squares();
        Console.WriteLine(s.render());
        Console.WriteLine(s.render());
        Console.WriteLine(new Countdown(5).render());
    }
}
