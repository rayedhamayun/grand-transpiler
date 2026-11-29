abstract class Report {
    protected int lines = 0;

    abstract String title();

    abstract String row(int i);

    int rows() {
        return 3;
    }

    String render() {
        String out = "== " + title() + " ==";
        for (int i = 1; i <= rows(); i++) {
            out = out + " | " + row(i);
            lines++;
        }
        return out + " (" + lines + " lines)";
    }
}

class Squares extends Report {
    @Override
    String title() {
        return "squares";
    }

    @Override
    String row(int i) {
        return i + "^2=" + i * i;
    }
}

class Countdown extends Report {
    private int from;

    Countdown(int from) {
        this.from = from;
    }

    @Override
    String title() {
        return "countdown from " + from;
    }

    @Override
    String row(int i) {
        return "" + (from - i + 1);
    }

    @Override
    int rows() {
        return from;
    }
}

public class Prog {
    public static void run() {
        Squares s = new Squares();
        System.out.println(s.render());
        System.out.println(s.render());
        System.out.println(new Countdown(5).render());
    }
}
