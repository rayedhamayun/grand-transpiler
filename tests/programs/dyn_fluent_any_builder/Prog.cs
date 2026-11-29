using System;

class Sentence
{
    public string text = "";
    public int words = 0;

    public Sentence add(string w)
    {
        text = text + (text == "" ? "" : " ") + w;
        words++;
        return this;
    }
}

public class Prog
{
    static dynamic build(dynamic start)
    {
        return start.add("hello").add("world");
    }

    public static void run()
    {
        dynamic s = new Sentence();
        dynamic r = build(s);
        Console.WriteLine(r.text);
        Console.WriteLine(build(r).text);
        Console.WriteLine(r.add("again").words);
    }
}
