using System;

class Element
{
    public string tag;
    public dynamic first;
    public dynamic second;

    public Element(string tag, dynamic first, dynamic second)
    {
        this.tag = tag;
        this.first = first;
        this.second = second;
    }
}

public class Prog
{
    static string render(dynamic n)
    {
        if (n == null)
        {
            return "";
        }
        if (n is string)
        {
            return n;
        }
        return "<" + n.tag + ">" + render(n.first) + render(n.second) + "</" + n.tag + ">";
    }

    static int textLength(dynamic n)
    {
        if (n == null)
        {
            return 0;
        }
        if (n is string)
        {
            return n.Length;
        }
        return textLength(n.first) + textLength(n.second);
    }

    public static void run()
    {
        Element doc = new Element("p", "hi ", new Element("b", "there", null));
        Console.WriteLine(render(doc));
        Console.WriteLine(textLength(doc));
        doc.second.second = new Element("i", "!", "?");
        Console.WriteLine(render(doc));
        Console.WriteLine(textLength(doc.second));
    }
}
