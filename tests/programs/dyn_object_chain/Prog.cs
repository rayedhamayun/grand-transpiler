using System;

class Builder
{
    public string text = "";

    public Builder add(string part)
    {
        text = text + part;
        return this;
    }
}

public class Prog
{
    public static void run()
    {
        dynamic b = new Builder();
        dynamic same = b.add("a").add("b");
        same.add("c");
        Console.WriteLine(b.text);
    }
}
