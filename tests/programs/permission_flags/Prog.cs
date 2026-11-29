using System;

class Perms
{
    public static int READ = 1;
    public static int WRITE = 2;
    public static int EXEC = 4;
    public static int ADMIN = 8;
    public int bits = 0;

    public Perms grant(int flag)
    {
        bits = bits | flag;
        return this;
    }

    public Perms revoke(int flag)
    {
        bits = bits & ~flag;
        return this;
    }

    public Perms toggle(int flag)
    {
        bits ^= flag;
        return this;
    }

    public bool has(int flag)
    {
        return (bits & flag) == flag;
    }

    public string text()
    {
        return (has(Perms.READ) ? "r" : "-") + (has(Perms.WRITE) ? "w" : "-") + (has(Perms.EXEC) ? "x" : "-") + (has(Perms.ADMIN) ? "A" : "-");
    }

    public int count()
    {
        int n = 0;
        int b = bits;
        while (b != 0)
        {
            n += b & 1;
            b = b >> 1;
        }
        return n;
    }
}

public class Prog
{
    public static void run()
    {
        Perms p = new Perms().grant(Perms.READ).grant(Perms.WRITE);
        Console.WriteLine(p.text() + " " + p.bits + " " + p.count());
        p.toggle(Perms.EXEC).revoke(Perms.WRITE);
        Console.WriteLine(p.text() + " " + p.bits + " " + p.count());
        p.grant(Perms.READ | Perms.WRITE | Perms.ADMIN).toggle(Perms.READ);
        Console.WriteLine(p.text() + " " + p.bits + " " + p.count() + " " + (p.has(Perms.WRITE | Perms.ADMIN) ? "power" : "limited"));
        Console.WriteLine((p.bits << 2) + " " + (p.bits >> 1) + " " + (~p.bits & 15));
    }
}
