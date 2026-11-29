class Parser {
    String parse(String text) {
        if (text.equals("one")) {
            return "1";
        }
        if (text.equals("two")) {
            return "2";
        }
        return text;
    }
}

public class Prog {
    public static void run() {
        Parser p = new Parser();
        System.out.println(p.parse("one"));
        System.out.println(p.parse("two"));
        System.out.println(p.parse("many"));
    }
}
