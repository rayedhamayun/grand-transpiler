using System;

class Entry
{
    public string key;
    public dynamic value;

    public Entry(dynamic key, int value)
    {
        this.key = key;
        this.value = value;
    }

    public void bump(dynamic by)
    {
        value += by;
    }
}

public class Prog
{
    public static void run()
    {
        dynamic k = "apples";
        Entry e = new Entry(k, 3);
        e.bump(4);
        Console.WriteLine(e.key + "=" + e.value);
        Entry f = new Entry(e.key + "!", e.value * 2);
        f.bump(e.value);
        Console.WriteLine(f.key + "=" + f.value + " " + f.key.Length);
    }
}
