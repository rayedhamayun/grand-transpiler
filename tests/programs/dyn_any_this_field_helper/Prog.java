class Formatter {
    String open;
    String close;

    Formatter(String open, String close) {
        this.open = open;
        this.close = close;
    }

    String wrap(String s) {
        return open + s + close;
    }
}

class Report {
    Object helper;
    int lines = 0;

    Report(Object helper) {
        this.helper = helper;
    }

    String line(int x) {
        lines++;
        return ((Formatter) helper).wrap("" + x) + " " + lines;
    }
}

public class Prog {
    public static void run() {
        Report r = new Report(new Formatter("[", "]"));
        System.out.println(r.line(4));
        System.out.println(r.line(5));
        r.helper = new Formatter("<", ">");
        System.out.println(r.line(6));
        System.out.println(((Formatter) r.helper).open + ((Formatter) r.helper).wrap("x"));
    }
}
