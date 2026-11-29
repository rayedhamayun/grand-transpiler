class Alert {
    int level;
    String text;

    Alert(int level, String text) {
        this.level = level;
        this.text = text;
    }
}

abstract class Handler {
    abstract String handle(Object event);
}

class Logger extends Handler {
    int lines = 0;

    @Override
    String handle(Object event) {
        lines++;
        if (event instanceof String) {
            return "log: " + event;
        }
        if (event instanceof Integer) {
            return "log: reading " + event;
        }
        return "log: alert " + ((Alert) event).text;
    }
}

class Thermostat extends Handler {
    int target = 20;

    @Override
    String handle(Object event) {
        if (event instanceof Integer) {
            int diff = (Integer) event - target;
            return diff > 0 ? "cool by " + diff : diff < 0 ? "heat by " + -diff : "steady";
        }
        if (event.equals("reset")) {
            target = 20;
            return "target reset";
        }
        return "ignored";
    }
}

class Pager extends Handler {
    int pages = 0;

    @Override
    String handle(Object event) {
        if (event instanceof Alert && ((Alert) event).level > 2) {
            pages++;
            return "page #" + pages + ": " + ((Alert) event).text;
        }
        return "quiet";
    }
}

class Subscription {
    Handler handler;
    Subscription next;

    Subscription(Handler handler, Subscription next) {
        this.handler = handler;
        this.next = next;
    }
}

class Bus {
    Subscription subs = null;
    int published = 0;

    void subscribe(Handler h) {
        subs = new Subscription(h, subs);
    }

    void publish(Object event) {
        published++;
        for (Subscription s = subs; s != null; s = s.next) {
            System.out.println("  " + s.handler.handle(event));
        }
    }
}

public class Prog {
    public static void run() {
        Bus bus = new Bus();
        Logger log = new Logger();
        Thermostat thermo = new Thermostat();
        Pager pager = new Pager();
        bus.subscribe(log);
        bus.subscribe(thermo);
        bus.subscribe(pager);
        System.out.println("23:");
        bus.publish(23);
        System.out.println("boot:");
        bus.publish("boot");
        System.out.println("minor alert:");
        bus.publish(new Alert(1, "disk 80%"));
        System.out.println("major alert:");
        bus.publish(new Alert(3, "disk full"));
        thermo.target = 25;
        System.out.println("18:");
        bus.publish(18);
        System.out.println("reset:");
        bus.publish("reset");
        System.out.println(log.lines + " " + pager.pages + " " + bus.published + " " + thermo.target);
    }
}
