class Size {
    int units;
    String source;

    Size(Object v) {
        if (v instanceof Integer) {
            units = (Integer) v;
            source = "number";
        } else {
            units = ((String) v).length();
            source = "text '" + v + "'";
        }
    }
}

public class Prog {
    public static void run() {
        Size a = new Size(7);
        Size b = new Size("abcd");
        System.out.println(a.units + " from " + a.source);
        System.out.println(b.units + " from " + b.source);
        System.out.println(new Size(a.units + b.units).units);
    }
}
