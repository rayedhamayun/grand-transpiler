class Metric {
    String name;
    int value;

    Metric(String name, int value) {
        this.name = name;
        this.value = value;
    }
}

class Entry {
    int level;
    Object payload;
    Entry next = null;

    Entry(int level, Object payload) {
        this.level = level;
        this.payload = payload;
    }
}

class Log {
    int minLevel;
    Entry first = null;
    Entry last = null;
    int debugs = 0;
    int infos = 0;
    int warns = 0;
    int errors = 0;
    int dropped = 0;

    Log(int minLevel) {
        this.minLevel = minLevel;
    }

    void write(int level, Object payload) {
        if (level < minLevel) {
            dropped++;
            return;
        }
        Entry e = new Entry(level, payload);
        if (last == null) {
            first = e;
        } else {
            last.next = e;
        }
        last = e;
        if (level == 0) {
            debugs++;
        } else if (level == 1) {
            infos++;
        } else if (level == 2) {
            warns++;
        } else {
            errors++;
        }
    }

    String format(Entry e) {
        String head = "[" + Prog.levelName(e.level) + "] ";
        Object p = e.payload;
        if (p instanceof String) {
            return head + p;
        }
        if (p instanceof Integer) {
            return head + "code " + p;
        }
        Metric m = (Metric) p;
        return head + m.name + "=" + m.value + (m.value > 100 ? " (high)" : "");
    }

    int flush() {
        int n = 0;
        for (Entry e = first; e != null; e = e.next) {
            System.out.println(format(e));
            n++;
        }
        first = null;
        last = null;
        return n;
    }
}

public class Prog {
    static String levelName(int level) {
        if (level == 0) {
            return "debug";
        }
        if (level == 1) {
            return "info";
        }
        return level == 2 ? "warn" : "error";
    }

    public static void run() {
        Log log = new Log(1);
        log.write(0, "starting");
        log.write(1, "listening");
        log.write(2, 503);
        log.write(3, new Metric("latency", 250));
        log.write(1, new Metric("users", 12));
        log.write(0, 7);
        System.out.println(log.flush() + " flushed, " + log.dropped + " dropped");
        log.minLevel = 0;
        log.write(0, "debug on");
        log.write(2, new Metric("queue", 101));
        log.write(1, 200);
        System.out.println(log.flush() + " flushed");
        System.out.println(log.debugs + " " + log.infos + " " + log.warns + " " + log.errors);
        System.out.println(log.flush() + " left");
    }
}
