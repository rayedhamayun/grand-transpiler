class Counter {
    int count = 0;

    int tick() {
        count = count + 1;
        return count;
    }
}

class Station {
    Counter attached = new Counter();

    int attach(Counter c) {
        attached = c;
        return c.tick();
    }
}

public class Prog {
    public static void run() {
        Object station = new Station();
        Object counter = new Counter();
        ((Counter) counter).tick();
        System.out.println(((Station) station).attach((Counter) counter));
        System.out.println(((Station) station).attached.count);
    }
}
