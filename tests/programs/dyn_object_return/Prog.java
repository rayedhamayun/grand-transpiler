class Counter {
    int count = 0;
    int step;

    Counter(int step) {
        this.step = step;
    }

    int tick() {
        count += step;
        return count;
    }
}

public class Prog {
    static Counter make(int step) {
        return new Counter(step);
    }

    public static void run() {
        Counter c = make(7);
        c.tick();
        System.out.println(c.tick());
        System.out.println(make(1).tick());
    }
}
