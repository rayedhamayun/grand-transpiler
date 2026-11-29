using System;

class Alert
{
    public int level;
    public string text;

    public Alert(int level, string text)
    {
        this.level = level;
        this.text = text;
    }
}

class Logger
{
    public int lines = 0;

    public string handle(dynamic evt)
    {
        lines++;
        if (evt is string)
        {
            return "log: " + evt;
        }
        if (evt is int)
        {
            return "log: reading " + evt;
        }
        return "log: alert " + evt.text;
    }
}

class Thermostat
{
    public int target = 20;

    public string handle(dynamic evt)
    {
        if (evt is int)
        {
            int diff = evt - target;
            return diff > 0 ? "cool by " + diff : diff < 0 ? "heat by " + -diff : "steady";
        }
        if (evt is string && evt == "reset")
        {
            target = 20;
            return "target reset";
        }
        return "ignored";
    }
}

class Pager
{
    public int pages = 0;

    public string handle(dynamic evt)
    {
        if (evt is Alert && evt.level > 2)
        {
            pages++;
            return "page #" + pages + ": " + evt.text;
        }
        return "quiet";
    }
}

class Subscription
{
    public dynamic handler;
    public dynamic next;

    public Subscription(dynamic handler, dynamic next)
    {
        this.handler = handler;
        this.next = next;
    }
}

class Bus
{
    public dynamic subs = null;
    public int published = 0;

    public void subscribe(dynamic h)
    {
        subs = new Subscription(h, subs);
    }

    public void publish(dynamic evt)
    {
        published++;
        dynamic s = subs;
        while (s != null)
        {
            Console.WriteLine("  " + s.handler.handle(evt));
            s = s.next;
        }
    }
}

public class Prog
{
    public static void run()
    {
        Bus bus = new Bus();
        Logger log = new Logger();
        Thermostat thermo = new Thermostat();
        Pager pager = new Pager();
        bus.subscribe(log);
        bus.subscribe(thermo);
        bus.subscribe(pager);
        Console.WriteLine("23:");
        bus.publish(23);
        Console.WriteLine("boot:");
        bus.publish("boot");
        Console.WriteLine("minor alert:");
        bus.publish(new Alert(1, "disk 80%"));
        Console.WriteLine("major alert:");
        bus.publish(new Alert(3, "disk full"));
        thermo.target = 25;
        Console.WriteLine("18:");
        bus.publish(18);
        Console.WriteLine("reset:");
        bus.publish("reset");
        Console.WriteLine(log.lines + " " + pager.pages + " " + bus.published + " " + thermo.target);
    }
}
