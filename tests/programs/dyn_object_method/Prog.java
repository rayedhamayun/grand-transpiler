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
    public static void run() {
        Counter c = new Counter(3);
        c.tick();
        c.tick();
        System.out.println(c.tick());
    }
}
