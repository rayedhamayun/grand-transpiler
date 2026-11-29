public class Prog {
    static String repeat(String s, int n) {
        String out = "";
        for (int i = 0; i < n; i++) {
            out = out + s;
        }
        return out;
    }

    static String padLeft(String s, int width, String fill) {
        String out = s;
        while (out.length() < width) {
            out = fill + out;
        }
        return out;
    }

    static String box(String text) {
        String edge = "+" + repeat("-", text.length() + 2) + "+";
        return edge + "|" + " " + text + " " + "|" + edge;
    }

    public static void run() {
        System.out.println(repeat("ab", 3) + "|" + repeat("x", 0) + "|");
        System.out.println(padLeft("42", 6, "0") + " " + padLeft("toolong", 3, "*"));
        System.out.println(box("hi"));
        String a = repeat("na", 4) + " batman";
        String b = "nananana" + " " + "batman";
        System.out.println(a.equals(b) ? "same text" : "different text");
        System.out.println(a.length() + b.length() + " " + (a.length() > 10 ? "long" : "short"));
        String table = "";
        for (int i = 1; i <= 3; i++) {
            table = table + padLeft("" + i * i * i, 4, " ") + ";";
        }
        System.out.println(table);
    }
}
