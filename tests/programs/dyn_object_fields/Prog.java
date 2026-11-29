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
        Counter c = new Counter(2);
        c.count = 100;
        c.step = c.step * 5;
        c.tick();
        System.out.println(c.count + " " + c.step);
    }
}
